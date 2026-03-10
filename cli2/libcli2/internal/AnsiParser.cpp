/**
 * @file AnsiParser.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/internal/AnsiParser.hpp>

namespace cli2::internal
{
    void AnsiParser::reset() 
    {
        state  = State::NORMAL;
        csiLength = 0;
    }

    void AnsiParser::feed(char c) 
    {
        switch (state)
        {
        case State::NORMAL: handleNormal(c); break;
        case State::ESCAPE: handleEscape(c); break;
        case State::CSI:    handleCsi(c);    break;
        case State::SS3:    handleSs3(c);    break;
        }
    }

    Key AnsiParser::getKey() 
    {
        Key key = pending.front();
        pending.pop();
        return key;
    }

    void AnsiParser::emit(KeyCode code, char ch) 
    {
        if (not pending.full())
            pending.push({code, ch});
    }

    void AnsiParser::handleNormal(char c) 
    {
        if (c == '\x1B')           
        { 
            state = State::ESCAPE; 
            return; 
        }

        if (c == '\r' or c == '\n')
        { 
            emit(KeyCode::ENTER);     
            return; 
        }

        if (c == '\t')             
        { 
            emit(KeyCode::TAB);       
            return; 
        }

        if (c == 0x7F or c == '\b')
        { 
            emit(KeyCode::BACKSPACE); 
            return; 
        }

        if (c >= 1 and c <= 26)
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

    void AnsiParser::handleEscape(char c) 
    {
        if (c == '[')
        {
            state  = State::CSI;
            csiLength = 0;
            return;
        }

        if (c == 'O')
        {
            state = State::SS3;
            return;
        }

        state = State::NORMAL;
        emit(KeyCode::ESCAPE);

        if (c != '\x1B') 
            handleNormal(c);
        else             
            state = State::ESCAPE;
    }

    void AnsiParser::handleSs3(char c) 
    {
        state = State::NORMAL;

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

    void AnsiParser::handleCsi(char c) 
    {
        if (c >= 0x20 and c <= 0x3F)
        {
            if (csiLength < sizeof(csiBuffer) - 1)
                csiBuffer[csiLength++] = c;
            return;
        }

        state = State::NORMAL;

        if (csiLength == 0)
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

        if (c == '~' and csiLength > 0)
        {
            uint16_t n = 0;

            for (uint8_t i = 0; i < csiLength; ++i)
            {
                if (csiBuffer[i] >= '0' and csiBuffer[i] <= '9')
                    n = static_cast<uint16_t>(n * 10 + (csiBuffer[i] - '0'));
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
