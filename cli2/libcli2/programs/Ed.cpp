/**
 * @file programs/Ed.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/programs/Ed.hpp>
#include <libcli2/internal/TerminalImpl.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/File.hpp>

#include <etl/span.h>
#include <cstring>
#include <algorithm>

namespace cli2::programs
{
    // -----------------------------------------------------------------------
    // Public interface
    // -----------------------------------------------------------------------

    etl::string_view Ed::getSynopsis() const noexcept
    {
        return "ed <path>";
    }

    int Ed::run(const Arguments& args, ProgramContext& ctx)
    {
        if (!terminal_)
        {
            ctx.error.write("ed: not attached to a terminal\r\n");
            return 1;
        }
        if (args.size() < 2)
        {
            ctx.error.write("ed: missing file operand\r\n");
            ctx.error.write("Usage: ed <path>\r\n");
            return 1;
        }
        if (!ctx.hasFilesystem())
        {
            ctx.error.write("ed: no filesystem available\r\n");
            return 1;
        }

        output_ = &ctx.output;
        error_  = &ctx.error;
        fs_     = &ctx.getFilesystem();

        // Resolve and store path
        internal::PathUtils::resolve(ctx.cwd, args[1], filePath_);

        // Load (or start empty if file does not exist)
        lines_.clear();
        cursorRow_ = 0;
        cursorCol_ = 0;
        scrollTop_ = 0;
        modified_  = false;

        loadFile();  // failure → start with one empty line

        if (lines_.empty())
            lines_.push_back(EdLine{});

        // Initial render and enter raw mode
        initialRender();
        terminal_->setRawKeyHandler(&Ed::onKey, this);

        return 0;  // returns immediately; raw mode handles the rest
    }

    // -----------------------------------------------------------------------
    // File I/O
    // -----------------------------------------------------------------------

    bool Ed::loadFile() noexcept
    {
        auto* file = fs_->createFileHandle(filePath_);
        if (!file || !file->open(libcli2::filesystem::File::READ_ONLY))
            return false;

        etl::array<uint8_t, 128> chunk;
        EdLine currentLine;

        while (true)
        {
            size_t got = file->read(etl::span<uint8_t>(chunk.data(), chunk.size()));
            if (got == 0) break;

            for (size_t i = 0; i < got; ++i)
            {
                char c = static_cast<char>(chunk[i]);
                if (c == '\r') continue;   // ignore CR
                if (c == '\n')
                {
                    if (!lines_.full())
                        lines_.push_back(currentLine);
                    currentLine.clear();
                }
                else
                {
                    if (!currentLine.full())
                        currentLine += c;
                }
            }
        }
        // last line (may not end with '\n')
        if (!lines_.full())
            lines_.push_back(currentLine);

        file->close();
        return !lines_.empty();
    }

    bool Ed::saveFile() noexcept
    {
        using Flags = libcli2::filesystem::File::Flags;
        auto* file = fs_->createFileHandle(filePath_);
        if (!file) return false;
        if (!file->open(Flags::WRITE_ONLY | Flags::CREATE | Flags::TRUNCATE))
            return false;

        for (size_t i = 0; i < lines_.size(); ++i)
        {
            const auto& ln = lines_[i];
            file->write(etl::span<const uint8_t>(
                reinterpret_cast<const uint8_t*>(ln.data()), ln.size()));
            const uint8_t nl = '\n';
            file->write(etl::span<const uint8_t>(&nl, 1));
        }
        file->sync();
        file->close();
        return true;
    }

    // -----------------------------------------------------------------------
    // Rendering
    // -----------------------------------------------------------------------

    void Ed::gotoXY(size_t row, size_t col) noexcept
    {
        write("\x1b[");
        output_->writeUInt(static_cast<uint64_t>(row));
        putChar(';');
        output_->writeUInt(static_cast<uint64_t>(col));
        putChar('H');
    }

    void Ed::initialRender() noexcept
    {
        write("\x1b[2J");   // clear whole screen
        renderContent();
        renderStatusBar();
        moveCursorToPos();
    }

    void Ed::renderContent() noexcept
    {
        for (size_t sr = 1; sr <= DISPLAY_ROWS; ++sr)
            renderLine(sr, scrollTop_ + sr - 1);
    }

    void Ed::renderLine(size_t screenRow, size_t lineIdx) noexcept
    {
        gotoXY(screenRow, 1);
        eraseToEol();
        if (lineIdx < lines_.size())
            write(lines_[lineIdx]);
    }

    void Ed::renderStatusBar() noexcept
    {
        gotoXY(DISPLAY_ROWS + 1, 1);
        write("\x1b[7m");   // reverse video
        eraseToEol();
        write("  ");
        write(filePath_);
        if (modified_) write(" [+]");
        write("  |  Ln ");
        output_->writeUInt(static_cast<uint64_t>(cursorRow_ + 1));
        write(", Col ");
        output_->writeUInt(static_cast<uint64_t>(cursorCol_ + 1));
        write("  |  ^D save+exit  ^C exit");
        write("\x1b[0m");   // reset attributes
    }

    void Ed::moveCursorToPos() noexcept
    {
        size_t screenRow = (cursorRow_ - scrollTop_) + 1;
        size_t screenCol = cursorCol_ + 1;
        gotoXY(screenRow, screenCol);
    }

    void Ed::adjustScroll() noexcept
    {
        if (cursorRow_ < scrollTop_)
            scrollTop_ = cursorRow_;
        else if (cursorRow_ >= scrollTop_ + DISPLAY_ROWS)
            scrollTop_ = cursorRow_ - DISPLAY_ROWS + 1;
    }

    // -----------------------------------------------------------------------
    // Cursor helpers
    // -----------------------------------------------------------------------

    void Ed::clampCursorCol() noexcept
    {
        size_t lineLen = lines_[cursorRow_].size();
        if (cursorCol_ > lineLen)
            cursorCol_ = lineLen;
    }

    // -----------------------------------------------------------------------
    // Editing
    // -----------------------------------------------------------------------

    void Ed::insertChar(char c) noexcept
    {
        auto& line = lines_[cursorRow_];
        if (!line.full())
        {
            line.insert(cursorCol_, 1, c);
            ++cursorCol_;
            modified_ = true;
            // Repaint just this line then reposition cursor
            size_t sr = (cursorRow_ - scrollTop_) + 1;
            renderLine(sr, cursorRow_);
            renderStatusBar();
            moveCursorToPos();
        }
    }

    void Ed::insertNewline() noexcept
    {
        if (lines_.full()) return;
        auto& current = lines_[cursorRow_];
        EdLine newLine;
        newLine.assign(current.c_str() + cursorCol_,
                       current.size() - cursorCol_);
        current.erase(cursorCol_, current.size() - cursorCol_);

        lines_.insert(lines_.begin() + static_cast<int>(cursorRow_) + 1, newLine);
        ++cursorRow_;
        cursorCol_ = 0;
        modified_  = true;

        adjustScroll();
        renderContent();
        renderStatusBar();
        moveCursorToPos();
    }

    void Ed::doBackspace() noexcept
    {
        if (cursorCol_ > 0)
        {
            lines_[cursorRow_].erase(cursorCol_ - 1, 1);
            --cursorCol_;
            modified_ = true;
            size_t sr = (cursorRow_ - scrollTop_) + 1;
            renderLine(sr, cursorRow_);
            renderStatusBar();
            moveCursorToPos();
        }
        else if (cursorRow_ > 0)
        {
            // Join with previous line
            size_t prevLen = lines_[cursorRow_ - 1].size();
            lines_[cursorRow_ - 1].append(lines_[cursorRow_].c_str(),
                                           lines_[cursorRow_].size());
            lines_.erase(lines_.begin() + static_cast<int>(cursorRow_));
            --cursorRow_;
            cursorCol_ = prevLen;
            modified_  = true;
            adjustScroll();
            renderContent();
            renderStatusBar();
            moveCursorToPos();
        }
    }

    void Ed::doDelete() noexcept
    {
        auto& line = lines_[cursorRow_];
        if (cursorCol_ < line.size())
        {
            line.erase(cursorCol_, 1);
            modified_ = true;
            size_t sr = (cursorRow_ - scrollTop_) + 1;
            renderLine(sr, cursorRow_);
            renderStatusBar();
            moveCursorToPos();
        }
        else if (cursorRow_ + 1 < lines_.size())
        {
            // Join with next line
            line.append(lines_[cursorRow_ + 1].c_str(),
                        lines_[cursorRow_ + 1].size());
            lines_.erase(lines_.begin() + static_cast<int>(cursorRow_) + 1);
            modified_ = true;
            renderContent();
            renderStatusBar();
            moveCursorToPos();
        }
    }

    // -----------------------------------------------------------------------
    // Cursor movement
    // -----------------------------------------------------------------------

    void Ed::moveCursorUp() noexcept
    {
        if (cursorRow_ == 0) return;
        --cursorRow_;
        clampCursorCol();
        bool scrolled = (cursorRow_ < scrollTop_);
        adjustScroll();
        if (scrolled) renderContent();
        renderStatusBar();
        moveCursorToPos();
    }

    void Ed::moveCursorDown() noexcept
    {
        if (cursorRow_ + 1 >= lines_.size()) return;
        ++cursorRow_;
        clampCursorCol();
        bool scrolled = (cursorRow_ >= scrollTop_ + DISPLAY_ROWS);
        adjustScroll();
        if (scrolled) renderContent();
        renderStatusBar();
        moveCursorToPos();
    }

    void Ed::moveCursorLeft() noexcept
    {
        if (cursorCol_ > 0)
        {
            --cursorCol_;
        }
        else if (cursorRow_ > 0)
        {
            --cursorRow_;
            cursorCol_ = lines_[cursorRow_].size();
            bool scrolled = (cursorRow_ < scrollTop_);
            adjustScroll();
            if (scrolled) renderContent();
        }
        renderStatusBar();
        moveCursorToPos();
    }

    void Ed::moveCursorRight() noexcept
    {
        if (cursorCol_ < lines_[cursorRow_].size())
        {
            ++cursorCol_;
        }
        else if (cursorRow_ + 1 < lines_.size())
        {
            ++cursorRow_;
            cursorCol_ = 0;
            bool scrolled = (cursorRow_ >= scrollTop_ + DISPLAY_ROWS);
            adjustScroll();
            if (scrolled) renderContent();
        }
        renderStatusBar();
        moveCursorToPos();
    }

    void Ed::moveCursorLineHome() noexcept
    {
        cursorCol_ = 0;
        renderStatusBar();
        moveCursorToPos();
    }

    void Ed::moveCursorLineEnd() noexcept
    {
        cursorCol_ = lines_[cursorRow_].size();
        renderStatusBar();
        moveCursorToPos();
    }

    // -----------------------------------------------------------------------
    // Exit
    // -----------------------------------------------------------------------

    void Ed::exitEditor(bool save) noexcept
    {
        if (save)
        {
            if (!saveFile() && error_)
                error_->write("ed: failed to save file\r\n");
        }
        write("\x1b[2J");   // clear screen
        gotoXY(1, 1);
        if (terminal_)
        {
            terminal_->clearRawKeyHandler();
            terminal_->reprompt();
        }
    }

    // -----------------------------------------------------------------------
    // Raw-mode key handler
    // -----------------------------------------------------------------------

    void Ed::onKey(void* ctx, const Key& key) noexcept
    {
        static_cast<Ed*>(ctx)->handleKey(key);
    }

    void Ed::handleKey(const Key& key) noexcept
    {
        switch (key.code)
        {
        case KeyCode::PRINTABLE:  insertChar(key.ch);     break;
        case KeyCode::ENTER:      insertNewline();         break;
        case KeyCode::BACKSPACE:  doBackspace();           break;
        case KeyCode::DELETE_KEY: doDelete();              break;

        case KeyCode::ARROW_UP:   moveCursorUp();          break;
        case KeyCode::ARROW_DOWN: moveCursorDown();        break;
        case KeyCode::ARROW_LEFT: moveCursorLeft();        break;
        case KeyCode::ARROW_RIGHT:moveCursorRight();       break;

        case KeyCode::HOME:
        case KeyCode::CTRL_A:     moveCursorLineHome();    break;
        case KeyCode::END:
        case KeyCode::CTRL_E:     moveCursorLineEnd();     break;

        case KeyCode::CTRL_D:     exitEditor(true);        break;
        case KeyCode::CTRL_C:     exitEditor(false);       break;

        default: break;
        }
    }

} // namespace cli2::programs
