#pragma once

/**
 * @file LineEditor.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 *
 * VT100-aware interactive line editor.
 *
 * Call handleKey() for every Key produced by AnsiParser.
 * When isComplete() returns true, getLine() gives the finished input.
 * Call reset() to start a fresh line.
 *
 * The editor emits VT100 escape sequences via the supplied OutputStream
 * so the terminal display stays in sync without reprinting the prompt.
 */

#include <libcli2/Configuration.hpp>
#include <libcli2/Keys.hpp>
#include <libcli2/OutputStream.hpp>
#include <libcli2/internal/History.hpp>
#include <etl/string.h>
#include <cstring>

namespace cli2::internal
{
    class LineEditor
    {
    public:
        using Line = etl::string<Configuration::MAX_LINE_LENGTH>;

        LineEditor() = default;

        /**
         * @brief Callback invoked when TAB is pressed.
         * @param ctx     Opaque context pointer (e.g. TerminalImpl*).
         * @param prefix  The current first-word prefix typed so far.
         * @param out     Receives the completed program name on success.
         * @return true if a unique completion was found.
         */
        using Completer = bool(*)(void* ctx, etl::string_view prefix, etl::istring& out);

        void setOutput   (OutputStream& out)  { out_  = &out;  }
        void setHistory  (History&     hist)  { hist_ = &hist; }
        void setCompleter(Completer fn, void* ctx)  { completeFn_ = fn; completeCtx_ = ctx; }

        // ------------------------------------------------------------------ state queries

        bool isComplete()   const  { return complete_; }
        bool wasAborted()   const  { return aborted_;  }
        const char* getLine() const  { return line_.c_str(); }

        // ------------------------------------------------------------------ lifecycle

        void reset() ;

        // ------------------------------------------------------------------ key handling

        void handleKey(const Key& key) ;

    private:
        Line          line_;
        size_t        cursor_   = 0;
        bool          complete_ = false;
        bool          aborted_  = false;
        OutputStream* out_      = nullptr;
        History*      hist_     = nullptr;
        Completer     completeFn_  = nullptr;
        void*         completeCtx_ = nullptr;

        void vtLeft(size_t n) ;
        void vtRight(size_t n) ;
        void vtEraseEol() ;
        void repaintFromCursor() ;
        void replaceDisplayedLine(const char* newText) ;

        void insertChar(char c) ;
        void doBackspace() ;
        void doDelete() ;
        void killToEnd() ;
        void killLine() ;
        void killWord() ;

        void moveCursorLeft() ;
        void moveCursorRight() ;
        void moveCursorHome() ;
        void moveCursorEnd() ;

        void onEnter() ;
        void abortLine() ;
        void historyOlder() ;
        void historyNewer() ;
        void doTab() ;
    };

} // namespace cli2::internal
