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

        Ed()  : Program("ed", "Simple full-screen text editor") {}

        void setTerminal(internal::TerminalImpl& t)  { terminal_ = &t; }

        int              run(const Arguments& args, ProgramContext& ctx) override;
        etl::string_view getSynopsis() const  override;

    private:
        using EdLine = etl::string<Configuration::MAX_LINE_LENGTH>;

        internal::TerminalImpl*      terminal_ = nullptr;
        OutputStream*                output_   = nullptr;
        OutputStream*                error_    = nullptr;
        cli2::filesystem::System* fs_       = nullptr;

        etl::vector<EdLine, MAX_ED_LINES> lines_;
        etl::string<Configuration::MAX_PATH_LENGTH> filePath_;

        size_t cursorRow_ = 0;   ///< index into lines_
        size_t cursorCol_ = 0;   ///< column in current line (0-based)
        size_t scrollTop_ = 0;   ///< index of first visible line
        bool   modified_  = false;

        // ---- file I/O ---------------------------------------------------
        bool loadFile()  ;
        bool saveFile()  ;

        // ---- rendering --------------------------------------------------
        void initialRender()      ;
        void renderContent()      ;
        void renderLine(size_t screenRow, size_t lineIdx) ;
        void renderStatusBar()    ;
        void moveCursorToPos()    ;

        // ---- scroll -----------------------------------------------------
        void adjustScroll()       ;

        // ---- editing ----------------------------------------------------
        void insertChar(char c)   ;
        void insertNewline()      ;
        void doBackspace()        ;
        void doDelete()           ;

        // ---- cursor movement --------------------------------------------
        void moveCursorUp()       ;
        void moveCursorDown()     ;
        void moveCursorLeft()     ;
        void moveCursorRight()    ;
        void moveCursorLineHome() ;
        void moveCursorLineEnd()  ;
        void clampCursorCol()     ;

        // ---- exit -------------------------------------------------------
        void exitEditor(bool save) ;

        // ---- raw-mode callback ------------------------------------------
        static void onKey(void* ctx, const Key& key) ;
        void        handleKey(const Key& key)         ;

        // ---- VT100 helpers ----------------------------------------------
        void write(etl::string_view sv)  { if (output_) output_->write(sv); }
        void putChar(char c)             { if (output_) output_->putChar(c); }
        void eraseToEol()                { write("\x1b[K"); }
        void gotoXY(size_t row, size_t col) ; ///< 1-based VT100 cursor position
    };

} // namespace cli2::programs
