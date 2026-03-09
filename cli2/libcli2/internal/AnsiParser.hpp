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
        void reset() noexcept
        {
            state_  = State::NORMAL;
            csiLen_ = 0;
        }

        /** Feed one raw byte from the UART. */
        void feed(char c) noexcept
        {
            switch (state_)
            {
            case State::NORMAL:  handleNormal(c);  break;
            case State::ESCAPE:  handleEscape(c);  break;
            case State::CSI:     handleCsi(c);     break;
            }
        }

        bool hasKey() const noexcept { return !pending_.empty(); }

        /** Consume and return the oldest pending key. */
        Key getKey() noexcept
        {
            Key k = pending_.front();
            pending_.pop();
            return k;
        }

    private:
        enum class State : uint8_t { NORMAL, ESCAPE, CSI };

        State   state_   = State::NORMAL;
        char    csiBuf_[8]{};
        uint8_t csiLen_  = 0;

        etl::queue<Key, 4> pending_;

        void emit(KeyCode code, char ch = '\0') noexcept
        {
            if (!pending_.full())
                pending_.push({code, ch});
        }

        // ------------------------------------------------------------------- NORMAL

        void handleNormal(char c) noexcept
        {
            if (c == '\x1B')          { state_ = State::ESCAPE; return; }
            if (c == '\r' || c == '\n'){ emit(KeyCode::ENTER);      return; }
            if (c == '\t')            { emit(KeyCode::TAB);       return; }
            if (c == 0x7F || c == '\b'){ emit(KeyCode::BACKSPACE);  return; }

            // Ctrl+A … Ctrl+Z  (raw values 1-26)
            if (c >= 1 && c <= 26)
            {
                switch (c)
                {
                case 1:  emit(KeyCode::CTRL_A); return;
                case 3:  emit(KeyCode::CTRL_C); return;
                case 4:  emit(KeyCode::CTRL_D); return;
                case 5:  emit(KeyCode::CTRL_E); return;
                case 11: emit(KeyCode::CTRL_K); return;
                case 12: emit(KeyCode::CTRL_L); return;
                case 21: emit(KeyCode::CTRL_U); return;
                case 23: emit(KeyCode::CTRL_W); return;
                default: return; // Ignore other Ctrl combos
                }
            }

            if (c >= ' ')   // printable
                emit(KeyCode::PRINTABLE, c);
        }

        // ------------------------------------------------------------------- ESCAPE

        void handleEscape(char c) noexcept
        {
            if (c == '[')
            {
                state_  = State::CSI;
                csiLen_ = 0;
                return;
            }
            // Standalone ESC (or unrecognised 2-byte sequence)
            state_ = State::NORMAL;
            emit(KeyCode::ESCAPE);
            // Re-process this character as if it arrived normally
            if (c != '\x1B') handleNormal(c);
            else state_ = State::ESCAPE;
        }

        // ------------------------------------------------------------------- CSI

        void handleCsi(char c) noexcept
        {
            // Accumulate parameter / intermediate bytes
            if (c >= 0x20 && c <= 0x3F)
            {
                if (csiLen_ < sizeof(csiBuf_) - 1)
                    csiBuf_[csiLen_++] = c;
                return;
            }

            // Final byte
            state_ = State::NORMAL;

            if (csiLen_ == 0)
            {
                switch (c)
                {
                case 'A': emit(KeyCode::ARROW_UP);    return;
                case 'B': emit(KeyCode::ARROW_DOWN);  return;
                case 'C': emit(KeyCode::ARROW_RIGHT); return;
                case 'D': emit(KeyCode::ARROW_LEFT);  return;
                case 'H': emit(KeyCode::HOME);        return;
                case 'F': emit(KeyCode::END);         return;
                default:  return;
                }
            }

            // Sequences with numeric parameter: ESC [ <n> ~
            if (c == '~' && csiLen_ > 0)
            {
                uint16_t n = 0;
                for (uint8_t i = 0; i < csiLen_; ++i)
                {
                    if (csiBuf_[i] >= '0' && csiBuf_[i] <= '9')
                        n = static_cast<uint16_t>(n * 10 + (csiBuf_[i] - '0'));
                }
                switch (n)
                {
                case 1: emit(KeyCode::HOME);      return;
                case 3: emit(KeyCode::DELETE_KEY); return;
                case 4: emit(KeyCode::END);        return;
                case 5: emit(KeyCode::PAGE_UP);    return;
                case 6: emit(KeyCode::PAGE_DOWN);  return;
                default: return;
                }
            }
        }
    };

} // namespace cli2::internal
