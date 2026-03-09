#pragma once

/**
 * @file Keys.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <cstdint>

namespace cli2
{
    /**
     * @brief All key codes the ANSI parser can emit.
     *        For printable characters 'ch' in the Key struct carries the
     *        actual glyph; code will be PRINTABLE.
     */
    enum class KeyCode : uint16_t
    {
        NONE = 0,

        // Printable ASCII (space … ~)
        PRINTABLE,

        // Control / special keys
        ENTER,
        BACKSPACE,      // BS (0x08) or DEL (0x7F) sent by most terminals
        DELETE_KEY,     // VT sequence ESC[3~
        ESCAPE,
        TAB,

        // Cursor movement
        ARROW_UP,
        ARROW_DOWN,
        ARROW_LEFT,
        ARROW_RIGHT,
        HOME,
        END,
        PAGE_UP,
        PAGE_DOWN,

        // Common Ctrl+key shortcuts
        CTRL_A,  // move to beginning of line
        CTRL_C,  // interrupt
        CTRL_D,  // EOF / logout
        CTRL_E,  // move to end of line
        CTRL_K,  // kill to end of line
        CTRL_L,  // clear screen
        CTRL_U,  // kill whole line
        CTRL_W,  // kill word
    };

    /** A single decoded key event. */
    struct Key
    {
        KeyCode code = KeyCode::NONE;
        char    ch   = '\0';   ///< printable character (valid when code == PRINTABLE)
    };
}