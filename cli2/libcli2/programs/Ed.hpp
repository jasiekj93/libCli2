#pragma once

/**
 * @file programs/Ed.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 *
 * Simple full-screen text editor.
 *
 * Usage:  ed <path>
 *
 * Keys:
 *   Printable chars   — insert character
 *   Enter             — insert newline (split line)
 *   Backspace         — delete character before cursor
 *   Delete            — delete character at cursor
 *   Arrow keys        — move cursor
 *   Home / Ctrl-A     — move to start of line
 *   End  / Ctrl-E     — move to end of line
 *   Ctrl-D            — save and exit
 *   Ctrl-C            — exit without saving
 *
 * @note Call setTerminal() before registering, or use
 *       registerAll() from AllPrograms.hpp.
 */

#include <libcli2/Program.hpp>
#include <libcli2/filesystem/System.hpp>
#include <libcli2/filesystem/File.hpp>
#include <libcli2/Keys.hpp>

#include <etl/vector.h>
#include <etl/string.h>

namespace cli2::internal { class TerminalImpl; }

namespace cli2::programs
{
    class Ed : public Program
    {
    public:
        // Maximum lines the editor can hold in memory
        static constexpr size_t MAX_ED_LINES = 256;
        // Rows available for file content (last row is the status bar)
        static constexpr size_t DISPLAY_ROWS = 22;

        Ed() noexcept : Program("ed", "Simple full-screen text editor") {}

        void setTerminal(internal::TerminalImpl& t) noexcept { terminal_ = &t; }

        int              run(const Arguments& args, ProgramContext& ctx) override;
        etl::string_view getSynopsis() const noexcept override;

    private:
        using EdLine = etl::string<Configuration::MAX_LINE_LENGTH>;

        internal::TerminalImpl*      terminal_ = nullptr;
        OutputStream*                output_   = nullptr;
        OutputStream*                error_    = nullptr;
        libcli2::filesystem::System* fs_       = nullptr;

        etl::vector<EdLine, MAX_ED_LINES> lines_;
        etl::string<Configuration::MAX_PATH_LENGTH> filePath_;

        size_t cursorRow_ = 0;   ///< index into lines_
        size_t cursorCol_ = 0;   ///< column in current line (0-based)
        size_t scrollTop_ = 0;   ///< index of first visible line
        bool   modified_  = false;

        // ---- file I/O ---------------------------------------------------
        bool loadFile()  noexcept;
        bool saveFile()  noexcept;

        // ---- rendering --------------------------------------------------
        void initialRender()      noexcept;
        void renderContent()      noexcept;
        void renderLine(size_t screenRow, size_t lineIdx) noexcept;
        void renderStatusBar()    noexcept;
        void moveCursorToPos()    noexcept;

        // ---- scroll -----------------------------------------------------
        void adjustScroll()       noexcept;

        // ---- editing ----------------------------------------------------
        void insertChar(char c)   noexcept;
        void insertNewline()      noexcept;
        void doBackspace()        noexcept;
        void doDelete()           noexcept;

        // ---- cursor movement --------------------------------------------
        void moveCursorUp()       noexcept;
        void moveCursorDown()     noexcept;
        void moveCursorLeft()     noexcept;
        void moveCursorRight()    noexcept;
        void moveCursorLineHome() noexcept;
        void moveCursorLineEnd()  noexcept;
        void clampCursorCol()     noexcept;

        // ---- exit -------------------------------------------------------
        void exitEditor(bool save) noexcept;

        // ---- raw-mode callback ------------------------------------------
        static void onKey(void* ctx, const Key& key) noexcept;
        void        handleKey(const Key& key)         noexcept;

        // ---- VT100 helpers ----------------------------------------------
        void write(etl::string_view sv) noexcept { if (output_) output_->write(sv); }
        void putChar(char c)            noexcept { if (output_) output_->putChar(c); }
        void eraseToEol()               noexcept { write("\x1b[K"); }
        void gotoXY(size_t row, size_t col) noexcept; ///< 1-based VT100 cursor position
    };

} // namespace cli2::programs
