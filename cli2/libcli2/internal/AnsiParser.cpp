/**
 * @file AnsiParser.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/internal/AnsiParser.hpp>

namespace cli2::internal
{
    void AnsiParser::reset() noexcept
    {
        state_  = State::NORMAL;
        csiLen_ = 0;
    }

    void AnsiParser::feed(char c) noexcept
    {
        switch (state_)
        {
        case State::NORMAL: handleNormal(c); break;
        case State::ESCAPE: handleEscape(c); break;
        case State::CSI:    handleCsi(c);    break;
        case State::SS3:    handleSs3(c);    break;
        }
    }

    Key AnsiParser::getKey() noexcept
    {
        Key k = pending_.front();
        pending_.pop();
        return k;
    }

    void AnsiParser::emit(KeyCode code, char ch) noexcept
    {
        if (!pending_.full())
            pending_.push({code, ch});
    }

    void AnsiParser::handleNormal(char c) noexcept
    {
        if (c == '\x1B')           { state_ = State::ESCAPE; return; }
        if (c == '\r' || c == '\n'){ emit(KeyCode::ENTER);     return; }
        if (c == '\t')             { emit(KeyCode::TAB);       return; }
        if (c == 0x7F || c == '\b'){ emit(KeyCode::BACKSPACE); return; }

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
            default: return;
            }
        }

        if (c >= ' ')
            emit(KeyCode::PRINTABLE, c);
    }

    void AnsiParser::handleEscape(char c) noexcept
    {
        if (c == '[')
        {
            state_  = State::CSI;
            csiLen_ = 0;
            return;
        }
        if (c == 'O')
        {
            state_ = State::SS3;
            return;
        }
        state_ = State::NORMAL;
        emit(KeyCode::ESCAPE);
        if (c != '\x1B') handleNormal(c);
        else             state_ = State::ESCAPE;
    }

    void AnsiParser::handleSs3(char c) noexcept
    {
        state_ = State::NORMAL;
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

    void AnsiParser::handleCsi(char c) noexcept
    {
        if (c >= 0x20 && c <= 0x3F)
        {
            if (csiLen_ < sizeof(csiBuf_) - 1)
                csiBuf_[csiLen_++] = c;
            return;
        }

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
            case 1: emit(KeyCode::HOME);       return;
            case 3: emit(KeyCode::DELETE_KEY); return;
            case 4: emit(KeyCode::END);        return;
            case 5: emit(KeyCode::PAGE_UP);    return;
            case 6: emit(KeyCode::PAGE_DOWN);  return;
            default: return;
            }
        }
    }

} // namespace cli2::internal
