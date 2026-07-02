#include "Ed.hpp"

#include <cstring>
#include <algorithm>

#include <etl/span.h>

#include <libcli2/internal/TerminalImpl.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/File.hpp>

using namespace cli2;
using namespace cli2::programs;

// -----------------------------------------------------------------------
// Public interface
// -----------------------------------------------------------------------

etl::string_view Ed::getSynopsis() const 
{
    return "ed <path>";
}

int Ed::run(const Arguments& args, ProgramContext& ctx)
{
    if (not terminal)
    {
        ctx.error.write("ed: not attached to a terminal");
        ctx.error.newline();
        return 1;
    }
    if (args.size() < 2)
    {
        ctx.error.write("ed: missing file operand");
        ctx.error.newline();
        ctx.error.write("Usage: ed <path>");
        ctx.error.newline();
        return 1;
    }
    if (not ctx.hasFilesystem())
    {
        ctx.error.write("ed: no filesystem available");
        ctx.error.newline();
        return 1;
    }

    output = &ctx.output;
    error  = &ctx.error;
    fs = &ctx.getFilesystem();

    // Resolve and store path
    internal::PathUtils::resolve(ctx.cwd, args[1], filePath);

    // Load (or start empty if file does not exist)
    lines.clear();
    cursorRow = 0;
    cursorCol = 0;
    scrollTop = 0;
    modified = false;

    loadFile();  // failure → start with one empty line

    if (lines.empty())
        lines.push_back(EdLine{});

    // Initial render and enter raw mode
    initialRender();
    terminal->setRawKeyHandler(&Ed::onKey, this);

    return 0;  // returns immediately; raw mode handles the rest
}

// -----------------------------------------------------------------------
// File I/O
// -----------------------------------------------------------------------

bool Ed::loadFile() 
{
    auto* file = fs->createFileHandle(filePath);
    if (not file or not file->open(cli2::filesystem::File::READ_ONLY))
        return false;

    etl::array<uint8_t, 128> chunk;
    EdLine currentLine;

    while (true)
    {
        size_t got = file->read(etl::span<uint8_t>(chunk.data(), chunk.size()));
        if (got == 0) 
            break;

        for (size_t i = 0; i < got; ++i)
        {
            char c = static_cast<char>(chunk[i]);

            if (c == '\r') 
                continue;   // ignore CR

            if (c == '\n')
            {
                if (not lines.full())
                    lines.push_back(currentLine);
                currentLine.clear();
            }
            else
            {
                if (not currentLine.full())
                    currentLine += c;
            }
        }
    }
    // last line (may not end with '\n')
    if (not lines.full())
        lines.push_back(currentLine);

    file->close();
    return not lines.empty();
}

bool Ed::saveFile() 
{
    using Flags = filesystem::File::Flags;
    auto* file = fs->createFileHandle(filePath);

    if (not file) 
        return false;

    if (not file->open(Flags::WRITE_ONLY | Flags::CREATE | Flags::TRUNCATE))
        return false;

    for (size_t i = 0; i < lines.size(); ++i)
    {
        const auto& ln = lines[i];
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

void Ed::gotoXY(size_t row, size_t col) 
{
    write("\x1b[");
    output->writeUInt(static_cast<uint64_t>(row));
    putChar(';');
    output->writeUInt(static_cast<uint64_t>(col));
    putChar('H');
}

void Ed::initialRender() 
{
    write("\x1b[2J");   // clear whole screen
    renderContent();
    renderStatusBar();
    moveCursorToPos();
}

void Ed::renderContent() 
{
    for (size_t sr = 1; sr <= DISPLAY_ROWS; ++sr)
        renderLine(sr, scrollTop + sr - 1);
}

void Ed::renderLine(size_t screenRow, size_t lineIdx) 
{
    gotoXY(screenRow, 1);
    eraseToEol();
    if (lineIdx < lines.size())
        write(lines[lineIdx]);
}

void Ed::renderStatusBar() 
{
    gotoXY(DISPLAY_ROWS + 1, 1);
    write("\x1b[7m");   // reverse video
    eraseToEol();
    write("  ");
    write(filePath);
    if (modified) write(" [+]");
    write("  |  Ln ");
    output->writeUInt(static_cast<uint64_t>(cursorRow + 1));
    write(", Col ");
    output->writeUInt(static_cast<uint64_t>(cursorCol + 1));
    write("  |  ^D save+exit  ^C exit");
    write("\x1b[0m");   // reset attributes
}

void Ed::moveCursorToPos() 
{
    size_t screenRow = (cursorRow - scrollTop) + 1;
    size_t screenCol = cursorCol + 1;
    gotoXY(screenRow, screenCol);
}

void Ed::adjustScroll() 
{
    if (cursorRow < scrollTop)
        scrollTop = cursorRow;
    else if (cursorRow >= scrollTop + DISPLAY_ROWS)
        scrollTop = cursorRow - DISPLAY_ROWS + 1;
}

// -----------------------------------------------------------------------
// Cursor helpers
// -----------------------------------------------------------------------

void Ed::clampCursorCol() 
{
    size_t lineLen = lines[cursorRow].size();
    if (cursorCol > lineLen)
        cursorCol = lineLen;
}

// -----------------------------------------------------------------------
// Editing
// -----------------------------------------------------------------------

void Ed::insertChar(char c) 
{
    auto& line = lines[cursorRow];
    if (not line.full())
    {
        line.insert(cursorCol, 1, c);
        ++cursorCol;
        modified = true;
        // Repaint just this line then reposition cursor
        size_t sr = (cursorRow - scrollTop) + 1;
        renderLine(sr, cursorRow);
        renderStatusBar();
        moveCursorToPos();
    }
}

void Ed::insertNewline() 
{
    if (lines.full()) 
        return;

    auto& current = lines[cursorRow];
    EdLine newLine;
    newLine.assign(current.c_str() + cursorCol,
                    current.size() - cursorCol);
    current.erase(cursorCol, current.size() - cursorCol);

    lines.insert(lines.begin() + static_cast<int>(cursorRow) + 1, newLine);
    ++cursorRow;
    cursorCol = 0;
    modified  = true;

    adjustScroll();
    renderContent();
    renderStatusBar();
    moveCursorToPos();
}

void Ed::doBackspace() 
{
    if (cursorCol > 0)
    {
        lines[cursorRow].erase(cursorCol - 1, 1);
        --cursorCol;
        modified = true;
        size_t sr = (cursorRow - scrollTop) + 1;
        renderLine(sr, cursorRow);
        renderStatusBar();
        moveCursorToPos();
    }
    else if (cursorRow > 0)
    {
        // Join with previous line
        size_t prevLen = lines[cursorRow - 1].size();
        lines[cursorRow - 1].append(lines[cursorRow].c_str(),
                                        lines[cursorRow].size());
        lines.erase(lines.begin() + static_cast<int>(cursorRow));
        --cursorRow;
        cursorCol = prevLen;
        modified  = true;
        adjustScroll();
        renderContent();
        renderStatusBar();
        moveCursorToPos();
    }
}

void Ed::doDelete() 
{
    auto& line = lines[cursorRow];
    if (cursorCol < line.size())
    {
        line.erase(cursorCol, 1);
        modified = true;
        size_t sr = (cursorRow - scrollTop) + 1;
        renderLine(sr, cursorRow);
        renderStatusBar();
        moveCursorToPos();
    }
    else if (cursorRow + 1 < lines.size())
    {
        // Join with next line
        line.append(lines[cursorRow + 1].c_str(),
                    lines[cursorRow + 1].size());
        lines.erase(lines.begin() + static_cast<int>(cursorRow) + 1);
        modified = true;
        renderContent();
        renderStatusBar();
        moveCursorToPos();
    }
}

// -----------------------------------------------------------------------
// Cursor movement
// -----------------------------------------------------------------------

void Ed::moveCursorUp() 
{
    if (cursorRow == 0) 
        return;

    --cursorRow;
    clampCursorCol();
    bool scrolled = (cursorRow < scrollTop);
    adjustScroll();
    if (scrolled) renderContent();
    renderStatusBar();
    moveCursorToPos();
}

void Ed::moveCursorDown() 
{
    if (cursorRow + 1 >= lines.size()) 
        return;

    ++cursorRow;
    clampCursorCol();
    bool scrolled = (cursorRow >= scrollTop + DISPLAY_ROWS);
    adjustScroll();
    if (scrolled) renderContent();
    renderStatusBar();
    moveCursorToPos();
}

void Ed::moveCursorLeft() 
{
    if (cursorCol > 0)
    {
        --cursorCol;
    }
    else if (cursorRow > 0)
    {
        --cursorRow;
        cursorCol = lines[cursorRow].size();
        bool scrolled = (cursorRow < scrollTop);
        adjustScroll();
        if (scrolled) renderContent();
    }
    renderStatusBar();
    moveCursorToPos();
}

void Ed::moveCursorRight() 
{
    if (cursorCol < lines[cursorRow].size())
    {
        ++cursorCol;
    }
    else if (cursorRow + 1 < lines.size())
    {
        ++cursorRow;
        cursorCol = 0;
        bool scrolled = (cursorRow >= scrollTop + DISPLAY_ROWS);
        adjustScroll();
        if (scrolled) renderContent();
    }
    renderStatusBar();
    moveCursorToPos();
}

void Ed::moveCursorLineHome() 
{
    cursorCol = 0;
    renderStatusBar();
    moveCursorToPos();
}

void Ed::moveCursorLineEnd() 
{
    cursorCol = lines[cursorRow].size();
    renderStatusBar();
    moveCursorToPos();
}

// -----------------------------------------------------------------------
// Exit
// -----------------------------------------------------------------------

void Ed::exitEditor(bool save) 
{
    if (save)
    {
        if (!saveFile() && error)
            error->write("ed: failed to save file\r\n");
    }
    write("\x1b[2J");   // clear screen
    gotoXY(1, 1);
    if (terminal)
    {
        terminal->clearRawKeyHandler();
        terminal->reprompt();
    }
}

// -----------------------------------------------------------------------
// Raw-mode key handler
// -----------------------------------------------------------------------

void Ed::onKey(void* ctx, const Key& key) 
{
    static_cast<Ed*>(ctx)->handleKey(key);
}

void Ed::handleKey(const Key& key) 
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
