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

#include <cstring>

#include <etl/string.h>

#include <libcli2/Configuration.hpp>
#include <libcli2/Keys.hpp>
#include <libcli2/OutputStream.hpp>
#include <libcli2/internal/History.hpp>

namespace cli2::internal
{
    class LineEditor
    {
    public:
        using Line = etl::string<Configuration::MAX_LINE_LENGTH>;

        /**
         * @brief Callback invoked when TAB is pressed.
         * @param ctx     Opaque context pointer (e.g. TerminalImpl*).
         * @param prefix  The current first-word prefix typed so far.
         * @param out     Receives the completed program name on success.
         * @return true if a unique completion was found.
         */
        using Completer = bool(*)(void* ctx, etl::string_view prefix, etl::istring& out);

        LineEditor() = default;

        void reset();
        void handleKey(const Key& key);

        inline void setOutput(OutputStream& out) { this->out = &out; }
        inline void setHistory(History& hist) { this->history = &hist; }
        inline void setCompleter(Completer fn, void* ctx) { completeFunction = fn; completeContext = ctx; }

        inline bool isComplete() const { return complete; }
        inline bool wasAborted() const { return aborted;  }
        inline const char* getLine() const { return line.c_str(); }

        /**
         * @brief Reprint the current (incomplete) input and reposition the
         *        terminal cursor to match the internal cursor.  Used by
         *        Terminal::printLog() to restore the editing line after
         *        writing a log message.
         */
        void reprintCurrentLine();

    protected:
        void vtLeft(size_t n);
        void vtRight(size_t n);
        void vtEraseEol();
        void repaintFromCursor();
        void replaceDisplayedLine(const char* newText);

        void insertChar(char c);
        void doBackspace();
        void doDelete();
        void killToEnd();
        void killLine();
        void killWord();

        void moveCursorLeft();
        void moveCursorRight();
        void moveCursorHome();
        void moveCursorEnd();

        void onEnter();
        void abortLine();
        void historyOlder();
        void historyNewer();
        void doTab();

    private:
        Line line;
        size_t cursor = 0;
        bool complete = false;
        bool aborted = false;
        OutputStream* out = nullptr;
        History* history = nullptr;
        Completer completeFunction = nullptr;
        void* completeContext = nullptr;
    };

} // namespace cli2::internal
