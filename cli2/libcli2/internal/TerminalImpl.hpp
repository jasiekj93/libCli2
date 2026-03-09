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
        explicit TerminalImpl(OutputStream& out) noexcept;

        /**
         * @param out   Terminal output stream (UART TX or similar).
         * @param err   Error output stream (may be the same as out).
         */
        TerminalImpl(OutputStream& out, OutputStream& err) noexcept;

        // ------------------------------------------------------------------ configuration

        /** Attach a filesystem.  Required for filesystem-related programs. */
        void setFilesystem(libcli2::filesystem::System& fs) noexcept;

        /** Register a program.  Returns false if the registry is full. */
        bool addProgram(Program& prog) noexcept;

        // ------------------------------------------------------------------ Terminal interface

        /**
         * @brief Feed one character received from the UART.
         *        Call this from your UART ISR or polling loop.
         */
        void processChar(char c) noexcept override;

        /** Change the prompt string. */
        void setPrompt(etl::string_view p) noexcept override;

        /**
         * @brief Print banner + first prompt.
         *        Call once after configuration, before feeding characters.
         */
        void start() noexcept;

        // ------------------------------------------------------------------ accessors

        const char* getCwd() const noexcept { return cwd_.c_str(); }

        /** Read-only access to the registered program list. */
        const etl::vector<Program*, Configuration::MAX_PROGRAMS>& programs() const noexcept
        {
            return programs_;
        }

        // ------------------------------------------------------------------ raw-mode support

        /**
         * @brief Callback type for programs that take over raw key input (e.g. "ed").
         * @param ctx  Opaque pointer supplied to setRawKeyHandler.
         * @param key  The decoded key.
         */
        using RawKeyHandler = void(*)(void* ctx, const Key& key);

        /** Install a raw key handler. While active, keys bypass LineEditor. */
        void setRawKeyHandler(RawKeyHandler fn, void* ctx) noexcept
        {
            rawKeyFn_  = fn;
            rawKeyCtx_ = ctx;
        }

        /** Remove the raw key handler and return to normal line-editing mode. */
        void clearRawKeyHandler() noexcept
        {
            rawKeyFn_  = nullptr;
            rawKeyCtx_ = nullptr;
        }

        /** Show the prompt again (call from a raw-mode program on exit). */
        void reprompt() noexcept
        {
            lineEditor_.reset();
            showPrompt();
        }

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
        etl::string<Configuration::MAX_PATH_LENGTH>   cwd_;

        // One pipe buffer per inter-stage connection (MAX_PIPE_STAGES - 1)
        etl::array<PipeBuffer, Configuration::MAX_PIPE_STAGES - 1> pipes_;

        RawKeyHandler rawKeyFn_  = nullptr;
        void*         rawKeyCtx_ = nullptr;

        // ------------------------------------------------------------------ private methods

        void showPrompt() noexcept;
        void executeLine(const char* line) noexcept;
        void executePipeline(Pipeline& pl) noexcept;
        void runStage(Stage& stage, InputStream* stageIn, OutputStream& stageOut) noexcept;
        Program* findProgram(const char* name) const noexcept;
        void doBuiltinCd(etl::string_view path) noexcept;

        /** Tab-completion callback passed to LineEditor. */
        static bool doComplete(void* ctx, etl::string_view prefix, etl::istring& out) noexcept;
    };

} // namespace cli2::internal
