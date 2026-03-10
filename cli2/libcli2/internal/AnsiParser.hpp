#pragma once

/**
 * @file AnsiParser.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 *
 * State-machine ANSI/VT100 escape sequence decoder.
 *
 * Feed bytes one at a time via feed(c).  When a complete key has been decoded
 * hasKey() returns true and getKey() retrieves it.
 */

#include <etl/queue.h>

#include <libcli2/Keys.hpp>

namespace cli2::internal
{
    class AnsiParser
    {
    public:
        static constexpr size_t MAX_PENDING_KEYS = 4;
        static constexpr size_t CSI_BUFFER_SIZE = 8;

        /** Reset state machine. */
        void reset();

        /** Feed one raw byte from the UART. */
        void feed(char c);

        inline bool hasKey() const { return not pending.empty(); }

        /** Consume and return the oldest pending key. */
        Key getKey();

    private:
        enum class State : uint8_t 
        { 
            NORMAL, 
            ESCAPE, 
            CSI, 
            SS3 
        };

        State state = State::NORMAL;
        char csiBuffer[CSI_BUFFER_SIZE]{};
        uint8_t csiLength = 0;

        etl::queue<Key, MAX_PENDING_KEYS> pending;

        void emit(KeyCode code, char ch = '\0');
        void handleNormal(char c);
        void handleEscape(char c);
        void handleCsi(char c);
        void handleSs3(char c);
    };

} // namespace cli2::internal
