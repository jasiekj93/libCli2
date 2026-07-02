#include "Hexed.hpp"

#include <cstring>
#include <algorithm>

#include <etl/span.h>

#include <libcli2/internal/TerminalImpl.hpp>
#include <libcli2/internal/PathUtils.hpp>
#include <libcli2/filesystem/File.hpp>

using namespace cli2;
using namespace cli2::programs;

// Hex digit table
static constexpr char HEX[] = "0123456789abcdef";

// -----------------------------------------------------------------------
// Public interface
// -----------------------------------------------------------------------

etl::string_view Hexed::getSynopsis() const
{
    return "hexed <path>";
}

int Hexed::run(const Arguments& args, ProgramContext& ctx)
{
    if (not terminal)
    {
        ctx.error.write("hexed: not attached to a terminal");
        ctx.error.newline();
        return 1;
    }
    if (args.size() < 2)
    {
        ctx.error.write("hexed: missing file operand");
        ctx.error.newline();
        ctx.error.write("Usage: hexed <path>");
        ctx.error.newline();
        return 1;
    }
    if (not ctx.hasFilesystem())
    {
        ctx.error.write("hexed: no filesystem available");
        ctx.error.newline();
        return 1;
    }

    output = &ctx.output;
    error  = &ctx.error;
    fs     = &ctx.getFilesystem();

    internal::PathUtils::resolve(ctx.cwd, args[1], filePath);

    data.clear();
    cursorOffset = 0;
    cursorNibble = 0;
    scrollTop    = 0;
    modified     = false;

    loadFile();

    initialRender();
    terminal->setRawKeyHandler(&Hexed::onKey, this);
    return 0;
}

// -----------------------------------------------------------------------
// File I/O
// -----------------------------------------------------------------------

bool Hexed::loadFile()
{
    auto* file = fs->createFileHandle(filePath);
    if (not file or not file->open(cli2::filesystem::File::READ_ONLY))
        return false;   // new file — start with empty data

    etl::array<uint8_t, 64> chunk;
    while (true)
    {
        size_t got = file->read(etl::span<uint8_t>(chunk.data(), chunk.size()));
        if (got == 0) break;
        for (size_t i = 0; i < got && not data.full(); ++i)
            data.push_back(chunk[i]);
        if (got < chunk.size()) break;
    }
    file->close();
    return not data.empty();
}

bool Hexed::saveFile()
{
    using Flags = filesystem::File::Flags;
    auto* file = fs->createFileHandle(filePath);
    if (not file) return false;

    if (not file->open(Flags::WRITE_ONLY | Flags::CREATE | Flags::TRUNCATE))
        return false;

    file->write(etl::span<const uint8_t>(data.data(), data.size()));
    file->sync();
    file->close();
    return true;
}

// -----------------------------------------------------------------------
// VT100 helpers
// -----------------------------------------------------------------------

void Hexed::gotoXY(size_t row, size_t col)
{
    write("\x1b[");
    output->writeUInt(static_cast<uint64_t>(row));
    putChar(';');
    output->writeUInt(static_cast<uint64_t>(col));
    putChar('H');
}

// Screen-column (1-based) of a hex nibble.
// Layout: "XXXXXXXX  XX XX XX XX XX XX XX XX  XX XX XX XX XX XX XX XX  |................|"
//          ^col 1                                                       
// Offset occupies cols 1-8, "  " cols 9-10.
// High nibble of byte 0 is at col 11.
// Each byte: "XX "  (3 cols), extra blank after byte 7.
size_t Hexed::hexScreenCol(size_t byteCol, size_t nibble)
{
    size_t base;
    if (byteCol < 8)
        base = 11 + byteCol * 3;
    else
        base = 36 + (byteCol - 8) * 3;     // 36 = 11 + 8*3 + 1 (middle gap)
    return base + nibble;
}

// -----------------------------------------------------------------------
// Rendering
// -----------------------------------------------------------------------

void Hexed::initialRender()
{
    write("\x1b[2J");
    renderContent();
    renderStatusBar();
    moveCursorToNibble();
}

void Hexed::renderContent()
{
    for (size_t sr = 1; sr <= DISPLAY_ROWS; ++sr)
        renderRow(sr, scrollTop + sr - 1);
}

void Hexed::renderRow(size_t screenRow, size_t rowIdx)
{
    gotoXY(screenRow, 1);
    eraseToEol();

    size_t byteBase = rowIdx * BYTES_PER_ROW;
    if (byteBase >= data.size() && data.size() > 0)
        return;  // blank row

    // Offset
    uint32_t offset = static_cast<uint32_t>(byteBase);
    for (int shift = 28; shift >= 0; shift -= 4)
        putChar(HEX[(offset >> shift) & 0xfu]);
    write("  ");

    // Hex bytes
    for (size_t i = 0; i < BYTES_PER_ROW; ++i)
    {
        size_t idx = byteBase + i;
        if (idx < data.size())
        {
            putChar(HEX[(data[idx] >> 4) & 0xfu]);
            putChar(HEX[data[idx] & 0xfu]);
        }
        else
        {
            write("  ");
        }
        putChar(' ');
        if (i == 7) putChar(' ');   // middle gap
    }

    // ASCII sidebar
    write("|");
    for (size_t i = 0; i < BYTES_PER_ROW; ++i)
    {
        size_t idx = byteBase + i;
        if (idx < data.size())
        {
            char c = static_cast<char>(data[idx]);
            putChar((c >= 0x20 && c < 0x7f) ? c : '.');
        }
        else
        {
            putChar(' ');
        }
    }
    putChar('|');
}

static void writeHexOffset32(cli2::OutputStream& out, uint32_t offset)
{
    for (int shift = 28; shift >= 0; shift -= 4)
        out.putChar(HEX[(offset >> shift) & 0xfu]);
}

void Hexed::renderStatusBar()
{
    gotoXY(DISPLAY_ROWS + 1, 1);
    write("\x1b[7m");
    eraseToEol();
    write("  ");
    write(filePath);
    if (modified) write(" [+]");
    write("  |  Off 0x");
    writeHexOffset32(*output, static_cast<uint32_t>(cursorOffset));
    write("  |  ^D save+exit  ^C exit");
    write("\x1b[0m");
}

void Hexed::moveCursorToNibble()
{
    size_t rowIdx   = cursorOffset / BYTES_PER_ROW;
    size_t byteCol  = cursorOffset % BYTES_PER_ROW;
    size_t screenRow = (rowIdx - scrollTop) + 1;
    size_t screenCol = hexScreenCol(byteCol, cursorNibble);
    gotoXY(screenRow, screenCol);
}

// -----------------------------------------------------------------------
// Scroll
// -----------------------------------------------------------------------

void Hexed::adjustScroll()
{
    size_t row = cursorOffset / BYTES_PER_ROW;
    if (row < scrollTop)
        scrollTop = row;
    else if (row >= scrollTop + DISPLAY_ROWS)
        scrollTop = row - DISPLAY_ROWS + 1;
}

// -----------------------------------------------------------------------
// Editing
// -----------------------------------------------------------------------

void Hexed::enterNibble(uint8_t nibble)
{
    if (cursorOffset >= data.size())
        return;

    uint8_t& byte = data[cursorOffset];
    if (cursorNibble == 0)
        byte = (byte & 0x0fu) | static_cast<uint8_t>(nibble << 4);
    else
        byte = (byte & 0xf0u) | nibble;

    modified = true;

    // Re-render the current row
    size_t rowIdx   = cursorOffset / BYTES_PER_ROW;
    size_t screenRow = (rowIdx - scrollTop) + 1;
    renderRow(screenRow, rowIdx);
    renderStatusBar();

    // Advance cursor to next nibble
    moveCursorRight();
}

void Hexed::moveCursorLeft()
{
    if (cursorNibble == 1)
    {
        cursorNibble = 0;
    }
    else
    {
        if (cursorOffset == 0) return;
        --cursorOffset;
        cursorNibble = 1;
    }
    adjustScroll();
    moveCursorToNibble();
}

void Hexed::moveCursorRight()
{
    if (cursorOffset >= data.size()) return;

    if (cursorNibble == 0)
    {
        cursorNibble = 1;
    }
    else
    {
        if (cursorOffset + 1 >= data.size()) return;
        ++cursorOffset;
        cursorNibble = 0;
    }
    adjustScroll();
    moveCursorToNibble();
}

void Hexed::moveCursorUp()
{
    if (cursorOffset < BYTES_PER_ROW) return;
    cursorOffset -= BYTES_PER_ROW;
    bool needsRedraw = (cursorOffset / BYTES_PER_ROW < scrollTop);
    adjustScroll();
    if (needsRedraw) renderContent();
    renderStatusBar();
    moveCursorToNibble();
}

void Hexed::moveCursorDown()
{
    if (cursorOffset + BYTES_PER_ROW >= data.size()) return;
    cursorOffset += BYTES_PER_ROW;
    bool needsRedraw = (cursorOffset / BYTES_PER_ROW >= scrollTop + DISPLAY_ROWS);
    adjustScroll();
    if (needsRedraw) renderContent();
    renderStatusBar();
    moveCursorToNibble();
}

// -----------------------------------------------------------------------
// Exit
// -----------------------------------------------------------------------

void Hexed::exitEditor(bool save)
{
    if (save)
        saveFile();

    terminal->clearRawKeyHandler();
    write("\x1b[2J\x1b[H");   // clear screen, home
    terminal->reprompt();
}

// -----------------------------------------------------------------------
// Key handler
// -----------------------------------------------------------------------

void Hexed::onKey(void* ctx, const Key& key)
{
    static_cast<Hexed*>(ctx)->handleKey(key);
}

void Hexed::handleKey(const Key& key)
{
    switch (key.code)
    {
    case KeyCode::PRINTABLE:
    {
        char c = key.ch;
        uint8_t nibble = 0xff;
        if (c >= '0' && c <= '9')      nibble = static_cast<uint8_t>(c - '0');
        else if (c >= 'a' && c <= 'f') nibble = static_cast<uint8_t>(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') nibble = static_cast<uint8_t>(c - 'A' + 10);
        if (nibble <= 0x0fu)
            enterNibble(nibble);
        break;
    }
    case KeyCode::CTRL_D:     exitEditor(true);   break;
    case KeyCode::CTRL_C:     exitEditor(false);  break;
    case KeyCode::ARROW_LEFT:  moveCursorLeft();  break;
    case KeyCode::ARROW_RIGHT: moveCursorRight(); break;
    case KeyCode::ARROW_UP:    moveCursorUp();    break;
    case KeyCode::ARROW_DOWN:  moveCursorDown();  break;
    default: break;
    }
}
