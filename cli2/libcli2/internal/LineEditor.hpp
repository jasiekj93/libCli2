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

        void setOutput (OutputStream& out) noexcept { out_  = &out;  }
        void setHistory(History&     hist) noexcept { hist_ = &hist; }

        // ------------------------------------------------------------------ state queries

        bool isComplete()   const noexcept { return complete_; }
        bool wasAborted()   const noexcept { return aborted_;  }
        const char* getLine() const noexcept { return line_.c_str(); }

        // ------------------------------------------------------------------ lifecycle

        void reset() noexcept;

        // ------------------------------------------------------------------ key handling

        void handleKey(const Key& key) noexcept;

    private:
        Line          line_;
        size_t        cursor_   = 0;
        bool          complete_ = false;
        bool          aborted_  = false;
        OutputStream* out_      = nullptr;
        History*      hist_     = nullptr;

        void vtLeft(size_t n) noexcept;
        void vtRight(size_t n) noexcept;
        void vtEraseEol() noexcept;
        void repaintFromCursor() noexcept;
        void replaceDisplayedLine(const char* newText) noexcept;

        void insertChar(char c) noexcept;
        void doBackspace() noexcept;
        void doDelete() noexcept;
        void killToEnd() noexcept;
        void killLine() noexcept;
        void killWord() noexcept;

        void moveCursorLeft() noexcept;
        void moveCursorRight() noexcept;
        void moveCursorHome() noexcept;
        void moveCursorEnd() noexcept;

        void onEnter() noexcept;
        void abortLine() noexcept;
        void historyOlder() noexcept;
        void historyNewer() noexcept;
    };

} // namespace cli2::internal
