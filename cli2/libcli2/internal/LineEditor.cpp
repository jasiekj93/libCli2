/**
 * @file LineEditor.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/internal/LineEditor.hpp>

namespace cli2::internal
{
    void LineEditor::reset() noexcept
    {
        line_.clear();
        cursor_   = 0;
        complete_ = false;
        aborted_  = false;
        if (hist_) hist_->resetCursor();
    }

    void LineEditor::handleKey(const Key& key) noexcept
    {
        if (complete_) return;

        switch (key.code)
        {
        case KeyCode::PRINTABLE:   insertChar(key.ch);   break;
        case KeyCode::ENTER:       onEnter();            break;
        case KeyCode::TAB:         doTab();              break;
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

    // ------------------------------------------------------------------ VT100 helpers

    void LineEditor::vtLeft(size_t n) noexcept
    {
        if (n == 0 || !out_) return;
        out_->write("\x1B["); out_->writeUInt(n); out_->putChar('D');
    }

    void LineEditor::vtRight(size_t n) noexcept
    {
        if (n == 0 || !out_) return;
        out_->write("\x1B["); out_->writeUInt(n); out_->putChar('C');
    }

    void LineEditor::vtEraseEol() noexcept
    {
        if (out_) out_->write("\x1B[K");
    }

    void LineEditor::repaintFromCursor() noexcept
    {
        if (!out_) return;
        out_->write(line_.c_str() + cursor_);
        vtEraseEol();
        size_t tail = line_.size() - cursor_;
        vtLeft(tail);
    }

    void LineEditor::replaceDisplayedLine(const char* newText) noexcept
    {
        if (!out_) return;
        vtLeft(cursor_);
        vtEraseEol();
        line_ = newText ? newText : "";
        cursor_ = line_.size();
        out_->write(line_.c_str());
    }

    // ------------------------------------------------------------------ editing

    void LineEditor::insertChar(char c) noexcept
    {
        if (line_.size() >= Configuration::MAX_LINE_LENGTH - 1) return;
        if (!out_) return;

        if (cursor_ == line_.size())
        {
            line_ += c;
            ++cursor_;
            out_->putChar(c);
        }
        else
        {
            line_.insert(cursor_, 1, c);
            ++cursor_;
            out_->write(line_.c_str() + cursor_ - 1);
            vtEraseEol();
            size_t tail = line_.size() - cursor_;
            vtLeft(tail);
        }
    }

    void LineEditor::doBackspace() noexcept
    {
        if (cursor_ == 0) return;
        line_.erase(cursor_ - 1, 1);
        --cursor_;
        vtLeft(1);
        repaintFromCursor();
    }

    void LineEditor::doDelete() noexcept
    {
        if (cursor_ >= line_.size()) return;
        line_.erase(cursor_, 1);
        repaintFromCursor();
    }

    void LineEditor::killToEnd() noexcept
    {
        if (cursor_ >= line_.size()) return;
        line_.erase(cursor_, line_.size() - cursor_);
        vtEraseEol();
    }

    void LineEditor::killLine() noexcept
    {
        if (line_.empty()) return;
        vtLeft(cursor_);
        vtEraseEol();
        line_.clear();
        cursor_ = 0;
    }

    void LineEditor::killWord() noexcept
    {
        if (cursor_ == 0) return;
        size_t end = cursor_;
        while (cursor_ > 0 && line_[cursor_ - 1] == ' ')  --cursor_;
        while (cursor_ > 0 && line_[cursor_ - 1] != ' ')  --cursor_;
        size_t nDeleted = end - cursor_;
        line_.erase(cursor_, nDeleted);
        vtLeft(nDeleted);
        repaintFromCursor();
    }

    // ------------------------------------------------------------------ cursor movement

    void LineEditor::moveCursorLeft() noexcept
    {
        if (cursor_ == 0) return;
        --cursor_;
        vtLeft(1);
    }

    void LineEditor::moveCursorRight() noexcept
    {
        if (cursor_ >= line_.size()) return;
        ++cursor_;
        vtRight(1);
    }

    void LineEditor::moveCursorHome() noexcept
    {
        if (cursor_ == 0) return;
        vtLeft(cursor_);
        cursor_ = 0;
    }

    void LineEditor::moveCursorEnd() noexcept
    {
        size_t remaining = line_.size() - cursor_;
        if (remaining == 0) return;
        vtRight(remaining);
        cursor_ = line_.size();
    }

    // ------------------------------------------------------------------ lifecycle

    void LineEditor::onEnter() noexcept
    {
        if (out_) out_->newline();
        if (hist_) hist_->push(etl::string_view(line_.c_str(), line_.size()));
        complete_ = true;
    }

    void LineEditor::abortLine() noexcept
    {
        if (out_) { out_->write("^C"); out_->newline(); }
        if (hist_) hist_->resetCursor();
        line_.clear();
        cursor_   = 0;
        aborted_  = true;
        complete_ = true;
    }

    // ------------------------------------------------------------------ history

    void LineEditor::historyOlder() noexcept
    {
        if (!hist_) return;
        const char* entry = hist_->older();
        if (entry) replaceDisplayedLine(entry);
    }

    void LineEditor::historyNewer() noexcept
    {
        if (!hist_) return;
        const char* entry = hist_->newer();
        replaceDisplayedLine(entry ? entry : "");
    }

    // ------------------------------------------------------------------ tab completion

    void LineEditor::doTab() noexcept
    {
        if (!completeFn_ || !out_) return;

        // Only complete the first token — bail if there is any space before the cursor
        for (size_t i = 0; i < cursor_; ++i)
            if (line_[i] == ' ') return;

        etl::string_view prefix(line_.data(), cursor_);
        if (prefix.size() < 2) return;

        etl::string<Configuration::MAX_ARGUMENT_LENGTH> completed;
        if (!completeFn_(completeCtx_, prefix, completed)) return;

        // Move terminal cursor back to start of the word
        vtLeft(cursor_);

        // Build new line: completed + ' ' + rest of original line after cursor
        Line newLine;
        newLine.append(completed.data(), completed.size());
        newLine += ' ';
        newLine.append(line_.c_str() + cursor_, line_.size() - cursor_);
        line_   = newLine;
        cursor_ = completed.size() + 1; // place cursor after the appended space

        // Repaint: write whole line from position 0, erase any leftover, step back to cursor
        out_->write(line_.c_str());
        vtEraseEol();
        size_t tail = line_.size() - cursor_;
        if (tail > 0) vtLeft(tail);
    }

} // namespace cli2::internal
