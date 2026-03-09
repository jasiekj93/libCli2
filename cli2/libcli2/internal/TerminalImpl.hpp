#pragma once

/**
 * @file TerminalImpl.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 *
 * Concrete Terminal implementation for UART-driven embedded CLI.
 *
 * ## Quick start
 * @code
 *   // 1. Provide an OutputStream backed by your UART TX
 *   class UartOut : public cli2::OutputStream {
 *       void putChar(char c) override { HAL_UART_Transmit(&huart1,(uint8_t*)&c,1,10); }
 *   };
 *
 *   // 2. Provide a filesystem (optional)
 *   MyFatFs myFs;
 *
 *   // 3. Build the terminal
 *   UartOut out;
 *   cli2::internal::TerminalImpl terminal(out);
 *   terminal.setFilesystem(myFs);
 *   terminal.setPrompt("mcu$ ");
 *
 *   // 4. Register programs
 *   cli2::programs::registerAll(terminal);
 *   MyProgram customProg("myprog", "does something");
 *   terminal.addProgram(customProg);
 *
 *   // 5. Start (prints the first prompt)
 *   terminal.start();
 *
 *   // 6. In UART RX callback / FreeRTOS task:
 *   terminal.processChar(receivedByte);
 * @endcode
 */

#include <libcli2/Terminal.hpp>
#include <libcli2/Program.hpp>
#include <libcli2/FileStream.hpp>
#include <libcli2/Configuration.hpp>

#include <libcli2/internal/AnsiParser.hpp>
#include <libcli2/internal/History.hpp>
#include <libcli2/internal/LineEditor.hpp>
#include <libcli2/internal/PipeBuffer.hpp>
#include <libcli2/internal/CommandParser.hpp>
#include <libcli2/internal/PathUtils.hpp>

#include <etl/string.h>
#include <etl/vector.h>
#include <etl/array.h>
#include <cstring>

namespace cli2::internal
{
    class TerminalImpl : public Terminal
    {
    public:
        // ------------------------------------------------------------------ construction

        /**
         * @param out   Terminal output stream (UART TX or similar).
         */
        explicit TerminalImpl(OutputStream& out) noexcept
            : out_(out), err_(out)
        {
            ::strncpy(cwd_, "/", sizeof(cwd_));
            lineEditor_.setOutput(out_);
            lineEditor_.setHistory(history_);
        }

        /**
         * @param out   Terminal output stream (UART TX or similar).
         * @param err   Error output stream (may be the same as out).
         */
        TerminalImpl(OutputStream& out, OutputStream& err) noexcept
            : out_(out), err_(err)
        {
            ::strncpy(cwd_, "/", sizeof(cwd_));
            lineEditor_.setOutput(out_);
            lineEditor_.setHistory(history_);
        }

        // ------------------------------------------------------------------ configuration

        /** Attach a filesystem.  Required for filesystem-related programs. */
        void setFilesystem(libcli2::filesystem::System& fs) noexcept
        {
            fs_ = &fs;
        }

        /** Register a program.  Returns false if the registry is full. */
        bool addProgram(Program& prog) noexcept
        {
            if (programs_.full()) return false;
            programs_.push_back(&prog);
            return true;
        }

        // ------------------------------------------------------------------ Terminal interface

        /**
         * @brief Feed one character received from the UART.
         *        Call this from your UART ISR or polling loop.
         */
        void processChar(char c) noexcept override
        {
            ansiParser_.feed(c);
            while (ansiParser_.hasKey())
            {
                lineEditor_.handleKey(ansiParser_.getKey());
                if (lineEditor_.isComplete())
                {
                    if (!lineEditor_.wasAborted())
                        executeLine(lineEditor_.getLine());
                    lineEditor_.reset();
                    showPrompt();
                }
            }
        }

        /** Change the prompt string. */
        void setPrompt(etl::string_view p) noexcept override
        {
            prompt_ = p;
        }

        /**
         * @brief Print banner + first prompt.
         *        Call once after configuration, before feeding characters.
         */
        void start() noexcept
        {
            showPrompt();
        }

        // ------------------------------------------------------------------ accessors

        const char* getCwd() const noexcept { return cwd_; }

    private:
        // ------------------------------------------------------------------ state

        OutputStream& out_;
        OutputStream& err_;

        libcli2::filesystem::System* fs_ = nullptr;

        AnsiParser ansiParser_;
        History    history_;
        LineEditor lineEditor_;

        etl::vector<Program*, Configuration::MAX_PROGRAMS> programs_;

        etl::string<Configuration::MAX_PROMPT_LENGTH> prompt_{"$ "};
        char cwd_[Configuration::MAX_PATH_LENGTH];

        // One pipe buffer per inter-stage connection (MAX_PIPE_STAGES - 1)
        etl::array<PipeBuffer, Configuration::MAX_PIPE_STAGES - 1> pipes_;

        // ------------------------------------------------------------------ prompt

        void showPrompt() noexcept
        {
            out_.write(prompt_.c_str());
        }

        // ------------------------------------------------------------------ line execution

        void executeLine(const char* line) noexcept
        {
            if (!line || *line == '\0') return;

            // Strip leading whitespace
            while (*line == ' ' || *line == '\t') ++line;
            if (*line == '\0') return;

            // ---- Built-in: cd ----
            if (::strncmp(line, "cd", 2) == 0 &&
                (line[2] == ' ' || line[2] == '\t' || line[2] == '\0'))
            {
                const char* arg = line + 2;
                while (*arg == ' ' || *arg == '\t') ++arg;
                doBuiltinCd(*arg ? arg : "/");
                return;
            }

            // ---- Built-in: exit / quit ----
            if (::strcmp(line, "exit") == 0 || ::strcmp(line, "quit") == 0)
            {
                out_.write("Goodbye.\r\n");
                return;
            }

            Pipeline pl = CommandParser::parse(line);
            if (pl.empty()) return;
            executePipeline(pl);
        }

        // ------------------------------------------------------------------ pipeline execution

        void executePipeline(Pipeline& pl) noexcept
        {
            const size_t n = pl.stages.size();

            // Reset pipe buffers
            for (auto& pb : pipes_) pb.reset();

            // Open a file for redirect (if needed)
            libcli2::filesystem::File* redirectFile = nullptr;
            OutputFileStream* redirectStream        = nullptr;

            // Static storage for the OutputFileStream object (no heap)
            alignas(OutputFileStream) char ofsStorage[sizeof(OutputFileStream)];

            if (pl.redirect.active() && fs_)
            {
                using Flags = libcli2::filesystem::File::Flags;
                unsigned flags = Flags::WRITE_ONLY | Flags::CREATE;
                if (pl.redirect.mode == RedirectMode::APPEND)
                    flags |= Flags::APPEND;
                else
                    flags |= Flags::TRUNCATE;

                redirectFile = fs_->createFileHandle(pl.redirect.path.c_str());
                if (redirectFile && redirectFile->open(flags))
                {
                    redirectStream = new (ofsStorage) OutputFileStream(*redirectFile);
                }
                else
                {
                    err_.write("Error: cannot open '");
                    err_.write(pl.redirect.path.c_str());
                    err_.write("' for writing\r\n");
                    return;
                }
            }

            // Execute each stage
            for (size_t i = 0; i < n; ++i)
            {
                Stage& stage = pl.stages[i];
                const bool isLast = (i == n - 1);

                // stdin
                InputStream* stageIn =
                    (i == 0) ? nullptr
                             : static_cast<InputStream*>(&pipes_[i - 1]);

                // stdout
                OutputStream* stageOut = nullptr;
                if (isLast)
                    stageOut = redirectStream ? static_cast<OutputStream*>(redirectStream)
                                             : &out_;
                else
                    stageOut = &pipes_[i];

                runStage(stage, stageIn, *stageOut);
            }

            // Cleanup redirect
            if (redirectFile)
            {
                redirectFile->sync();
                redirectFile->close();
                if (redirectStream)
                    redirectStream->~OutputFileStream();
            }
        }

        void runStage(Stage&        stage,
                      InputStream*  stageIn,
                      OutputStream& stageOut) noexcept
        {
            Program* prog = findProgram(stage.name());
            if (!prog)
            {
                err_.write(stage.name());
                err_.write(": command not found\r\n");
                return;
            }

            ProgramContext ctx{stageIn, stageOut, err_, fs_, cwd_};
            prog->run(stage.args, ctx);
        }

        // ------------------------------------------------------------------ program lookup

        Program* findProgram(const char* name) const noexcept
        {
            for (auto* p : programs_)
                if (p->getName() == etl::string_view(name))
                    return p;
            return nullptr;
        }

        // ------------------------------------------------------------------ built-in cd

        void doBuiltinCd(const char* path) noexcept
        {
            char resolved[Configuration::MAX_PATH_LENGTH];
            PathUtils::resolve(cwd_, path, resolved, sizeof(resolved));

            if (fs_)
            {
                auto info = fs_->getInfo(resolved);
                if (!info.has_value())
                {
                    err_.write("cd: ");
                    err_.write(resolved);
                    err_.write(": No such file or directory\r\n");
                    return;
                }
                if (info->type != libcli2::filesystem::Info::Type::DIRECTORY)
                {
                    err_.write("cd: ");
                    err_.write(resolved);
                    err_.write(": Not a directory\r\n");
                    return;
                }
            }

            ::strncpy(cwd_, resolved, sizeof(cwd_) - 1);
            cwd_[sizeof(cwd_) - 1] = '\0';
        }
    };

} // namespace cli2::internal