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

#include <libcli2/Keys.hpp>
#include <etl/queue.h>

namespace cli2::internal
{
    class AnsiParser
    {
    public:
        /** Reset state machine. */
        void reset() ;

        /** Feed one raw byte from the UART. */
        void feed(char c) ;

        bool hasKey() const  { return !pending_.empty(); }

        /** Consume and return the oldest pending key. */
        Key getKey() ;

    private:
        enum class State : uint8_t { NORMAL, ESCAPE, CSI, SS3 };

        State   state_   = State::NORMAL;
        char    csiBuf_[8]{};
        uint8_t csiLen_  = 0;

        etl::queue<Key, 4> pending_;

        void emit(KeyCode code, char ch = '\0') ;
        void handleNormal(char c) ;
        void handleEscape(char c) ;
        void handleCsi(char c) ;
        void handleSs3(char c) ;
    };

} // namespace cli2::internal
