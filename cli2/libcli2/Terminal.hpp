#pragma once

/**
 * @file Terminal.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <etl/string.h>

#include <libcli2/Configuration.hpp>
#include <libcli2/Program.hpp>
#include <libcli2/Keys.hpp>

namespace cli2
{
    class Terminal
    {
    public:
        /**
         * @brief Callback type for programs that take over raw key input (e.g. "ed").
         * @param ctx  Opaque pointer supplied to setRawKeyHandler.
         * @param key  The decoded key.
         */
        using RawKeyHandler = void(*)(void* ctx, const Key& key);
        using Programs = etl::vector<Program*, Configuration::MAX_PROGRAMS>;

        virtual ~Terminal() = default;

        /** Attach a filesystem.  Required for filesystem-related programs. */
        virtual void setFilesystem(cli2::filesystem::System& fs) = 0;

        /** Register a program.  Returns false if the registry is full. */
        virtual bool addProgram(Program& prog) = 0;

        /**
         * @brief Feed one character received from the UART.
         *        Call this from your UART ISR or polling loop.
         */
        virtual void processChar(char c) = 0;

        /** Change the prompt string. */
        virtual void setPrompt(etl::string_view p) = 0;

        /**
         * @brief Print banner + first prompt.
         *        Call once after configuration, before feeding characters.
         */
        virtual void start() = 0;

        virtual const char* getCwd() const = 0;

        /** Read-only access to the registered program list. */
        virtual const Programs& getPrograms() const = 0;

        /** Install a raw key handler. While active, keys bypass LineEditor. */
        virtual void setRawKeyHandler(RawKeyHandler fn, void* ctx) = 0;

        /** Remove the raw key handler and return to normal line-editing mode. */
        virtual void clearRawKeyHandler() = 0;

        /** Show the prompt again (call from a raw-mode program on exit). */
        virtual void reprompt() = 0;

        /**
         * @brief Print a log message from any task or interrupt context.
         *
         * Temporarily erases the prompt line, writes @p message followed by a
         * newline, and then reprints the prompt together with any partial input
         * the user has already typed — exactly as Linux does with kernel log
         * messages that arrive while a shell prompt is active.
         *
         * This method is safe to call at any time (e.g. from a background
         * FreeRTOS task) as long as the underlying OutputStream is
         * thread/ISR safe.  If the terminal is currently in raw-key mode
         * (e.g. inside "ed" or "hexed"), the message is printed on a
         * separate line without disturbing the editor screen.
         *
         * @param message  The log line to display (no trailing newline needed).
         */
        virtual void printLog(etl::string_view message) = 0;
    };

} // namespace cli2
