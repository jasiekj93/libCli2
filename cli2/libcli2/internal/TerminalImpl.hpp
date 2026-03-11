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

#include <cstring>

#include <etl/string.h>
#include <etl/vector.h>
#include <etl/array.h>

#include <libcli2/Terminal.hpp>
#include <libcli2/Program.hpp>
#include <libcli2/FileStream.hpp>

#include <libcli2/internal/AnsiParser.hpp>
#include <libcli2/internal/History.hpp>
#include <libcli2/internal/LineEditor.hpp>
#include <libcli2/internal/PipeBuffer.hpp>
#include <libcli2/internal/CommandParser.hpp>
#include <libcli2/internal/PathUtils.hpp>

namespace cli2::internal
{
    class TerminalImpl : public Terminal
    {
    public:
        using Prompt = etl::string<Configuration::MAX_PROMPT_LENGTH>;
        using Path = etl::string<Configuration::MAX_PATH_LENGTH>;
        using Pipes = etl::array<PipeBuffer, Configuration::MAX_PIPE_STAGES - 1>;

        /**
         * @param out   Terminal output stream (UART TX or similar).
         */
        explicit TerminalImpl(OutputStream& out);

        /**
         * @param out   Terminal output stream (UART TX or similar).
         * @param err   Error output stream (may be the same as out).
         */
        TerminalImpl(OutputStream& out, OutputStream& err);

        void setFilesystem(cli2::filesystem::System& fs) override;
        bool addProgram(Program& prog) override;
        void processChar(char c) override;
        void setPrompt(etl::string_view p) override;
        void start() override;

        inline const char* getCwd() const override { return cwd.c_str(); }

        inline const Programs& getPrograms() const override
        {
            return this->programs;
        }

        inline void setRawKeyHandler(RawKeyHandler fn, void* ctx) override
        {
            rawKeyFunction = fn;
            rawKeyContext = ctx;
        }

        inline void clearRawKeyHandler() override
        {
            rawKeyFunction = nullptr;
            rawKeyContext = nullptr;
        }

        inline void reprompt() override
        {
            lineEditor.reset();
            showPrompt();
        }

    protected:
        void showPrompt();
        void executeLine(const char* line);
        void executePipeline(Pipeline& pl);
        void runStage(Stage& stage, InputStream* stageIn, OutputStream& stageOut);
        Program* findProgram(const char* name) const;
        void doBuiltinCd(etl::string_view path);

        /** Tab-completion callback passed to LineEditor. */
        static bool doComplete(void* ctx, etl::string_view prefix, etl::istring& out);

    private:
        OutputStream& out;
        OutputStream& err;

        filesystem::System* fs = nullptr;

        AnsiParser ansiParser;
        History    history;
        LineEditor lineEditor;

        Programs programs;
        Prompt prompt{"$ "};
        Path cwd;

        // One pipe buffer per inter-stage connection (MAX_PIPE_STAGES - 1)
        Pipes pipes;

        RawKeyHandler rawKeyFunction = nullptr;
        void* rawKeyContext = nullptr;
    };

} // namespace cli2::internal
