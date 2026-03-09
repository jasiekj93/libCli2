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

        void reset() noexcept
        {
            line_.clear();
            cursor_   = 0;
            complete_ = false;
            aborted_  = false;
            if (hist_) hist_->resetCursor();
        }

        // ------------------------------------------------------------------ key handling

        void handleKey(const Key& key) noexcept
        {
            if (complete_) return;

            switch (key.code)
            {
            case KeyCode::PRINTABLE:   insertChar(key.ch);   break;
            case KeyCode::ENTER:       onEnter();            break;
            case KeyCode::BACKSPACE:   doBackspace();        break;
            case KeyCode::DELETE_KEY:  doDelete();           break;
            case KeyCode::ARROW_LEFT:  moveCursorLeft();     break;
            case KeyCode::ARROW_RIGHT: moveCursorRight();    break;
            case KeyCode::HOME:
            case KeyCode::CTRL_A:      moveCursorHome();     break;
            case KeyCode::END:
            case KeyCode::CTRL_E:      moveCursorEnd();      break;
            case KeyCode::ARROW_UP:    historyOlder();       break;
            case KeyCode::ARROW_DOWN:  historyNewer();       break;
            case KeyCode::CTRL_K:      killToEnd();          break;
            case KeyCode::CTRL_U:      killLine();           break;
            case KeyCode::CTRL_C:      abortLine();          break;
            case KeyCode::CTRL_W:      killWord();           break;
            default: break;
            }
        }

    private:
        Line          line_;
        size_t        cursor_   = 0;
        bool          complete_ = false;
        bool          aborted_  = false;
        OutputStream* out_      = nullptr;
        History*      hist_     = nullptr;

        // ------------------------------------------------------------------ VT100 helpers

        void vtLeft(size_t n) noexcept
        {
            if (n == 0 || !out_) return;
            out_->write("\x1B["); out_->writeUInt(n); out_->putChar('D');
        }

        void vtRight(size_t n) noexcept
        {
            if (n == 0 || !out_) return;
            out_->write("\x1B["); out_->writeUInt(n); out_->putChar('C');
        }

        void vtEraseEol() noexcept
        {
            if (out_) out_->write("\x1B[K");
        }

        /**
         * @brief Repaint line from cursor_ to end; leave VT100 cursor at cursor_.
         *
         * Invariant: VT100 cursor is at position cursor_ in the line,
         * immediately after calling this.
         */
        void repaintFromCursor() noexcept
        {
            if (!out_) return;
            // Print everything from cursor_ onward
            out_->write(line_.c_str() + cursor_);
            vtEraseEol(); // erase any remnant if line shrank
            size_t tail = line_.size() - cursor_;
            vtLeft(tail); // move VT100 cursor back to cursor_
        }

        /**
         * @brief Replace the entire displayed line with newText.
         *        After return: VT100 cursor is at end of newText, cursor_ = newText.size().
         */
        void replaceDisplayedLine(const char* newText) noexcept
        {
            if (!out_) return;
            vtLeft(cursor_);           // go to start of line content
            vtEraseEol();              // clear existing display
            line_ = newText ? newText : "";
            cursor_ = line_.size();
            out_->write(line_.c_str());
        }

        // ------------------------------------------------------------------ editing

        void insertChar(char c) noexcept
        {
            if (line_.size() >= Configuration::MAX_LINE_LENGTH - 1) return;
            if (!out_) return;

            if (cursor_ == line_.size())
            {
                // Append at end – fast path: just echo the character
                line_ += c;
                ++cursor_;
                out_->putChar(c);
            }
            else
            {
                // Insert in middle
                line_.insert(cursor_, 1, c);
                ++cursor_;
                // Print from the new char to the end, then reposition
                out_->write(line_.c_str() + cursor_ - 1);
                vtEraseEol();
                size_t tail = line_.size() - cursor_;
                vtLeft(tail);
            }
        }

        void doBackspace() noexcept
        {
            if (cursor_ == 0) return;
            line_.erase(cursor_ - 1, 1);
            --cursor_;
            vtLeft(1);
            repaintFromCursor();
        }

        void doDelete() noexcept
        {
            if (cursor_ >= line_.size()) return;
            line_.erase(cursor_, 1);
            repaintFromCursor();
        }

        void killToEnd() noexcept
        {
            if (cursor_ >= line_.size()) return;
            line_.erase(cursor_, line_.size() - cursor_);
            vtEraseEol();
        }

        void killLine() noexcept
        {
            if (line_.empty()) return;
            vtLeft(cursor_);
            vtEraseEol();
            line_.clear();
            cursor_ = 0;
        }

        void killWord() noexcept
        {
            if (cursor_ == 0) return;
            size_t end = cursor_;
            // Skip trailing spaces
            while (cursor_ > 0 && line_[cursor_ - 1] == ' ') --cursor_;
            // Skip word characters
            while (cursor_ > 0 && line_[cursor_ - 1] != ' ') --cursor_;
            size_t nDeleted = end - cursor_;
            line_.erase(cursor_, nDeleted);
            vtLeft(nDeleted);
            repaintFromCursor();
        }

        // ------------------------------------------------------------------ cursor movement

        void moveCursorLeft() noexcept
        {
            if (cursor_ == 0) return;
            --cursor_;
            vtLeft(1);
        }

        void moveCursorRight() noexcept
        {
            if (cursor_ >= line_.size()) return;
            ++cursor_;
            vtRight(1);
        }

        void moveCursorHome() noexcept
        {
            if (cursor_ == 0) return;
            vtLeft(cursor_);
            cursor_ = 0;
        }

        void moveCursorEnd() noexcept
        {
            size_t remaining = line_.size() - cursor_;
            if (remaining == 0) return;
            vtRight(remaining);
            cursor_ = line_.size();
        }

        // ------------------------------------------------------------------ misc

        void onEnter() noexcept
        {
            if (out_) out_->newline();
            if (hist_) hist_->push(line_.c_str());
            complete_ = true;
        }

        void abortLine() noexcept
        {
            if (out_) { out_->write("^C"); out_->newline(); }
            if (hist_) hist_->resetCursor();
            line_.clear();
            cursor_  = 0;
            aborted_ = true;
            complete_ = true;
        }

        // ------------------------------------------------------------------ history

        void historyOlder() noexcept
        {
            if (!hist_) return;
            const char* entry = hist_->older();
            if (entry) replaceDisplayedLine(entry);
        }

        void historyNewer() noexcept
        {
            if (!hist_) return;
            const char* entry = hist_->newer();
            replaceDisplayedLine(entry ? entry : "");
        }
    };

} // namespace cli2::internal
