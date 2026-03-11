#include "LineEditor.hpp"

using namespace cli2::internal;

void LineEditor::reset() 
{
    line.clear();
    cursor = 0;
    complete = false;
    aborted = false;

    if (history) 
        history->resetCursor();
}

void LineEditor::reprintCurrentLine()
{
    if (not out) 
        return;

    // Write the whole current line from the start
    out->write(line.c_str());

    // Move cursor back so the visual cursor matches the internal one
    size_t tail = line.size() - cursor;
    if (tail > 0)
        vtLeft(tail);
}

void LineEditor::handleKey(const Key& key) 
{
    if (complete) 
        return;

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

void LineEditor::vtLeft(size_t n) 
{
    if (n == 0 or not out) 
        return;

    out->write("\x1B["); 
    out->writeUInt(n); 
    out->putChar('D');
}

void LineEditor::vtRight(size_t n) 
{
    if (n == 0 or not out) 
        return;

    out->write("\x1B["); 
    out->writeUInt(n); 
    out->putChar('C');
}

void LineEditor::vtEraseEol() 
{
    if (out) 
        out->write("\x1B[K");
}

void LineEditor::repaintFromCursor() 
{
    if (not out) 
        return;

    out->write(line.c_str() + cursor);
    vtEraseEol();
    size_t tail = line.size() - cursor;
    vtLeft(tail);
}

void LineEditor::replaceDisplayedLine(const char* newText) 
{
    if (not out) 
        return;

    vtLeft(cursor);
    vtEraseEol();
    line = newText ? newText : "";
    cursor = line.size();
    out->write(line.c_str());
}

// ------------------------------------------------------------------ editing

void LineEditor::insertChar(char c) 
{
    if (line.size() >= Configuration::MAX_LINE_LENGTH - 1) 
        return;

    if (not out) 
        return;

    if (cursor == line.size())
    {
        line += c;
        ++cursor;
        out->putChar(c);
    }
    else
    {
        line.insert(cursor, 1, c);
        ++cursor;
        out->write(line.c_str() + cursor - 1);
        vtEraseEol();
        size_t tail = line.size() - cursor;
        vtLeft(tail);
    }
}

void LineEditor::doBackspace() 
{
    if (cursor == 0) 
        return;

    line.erase(cursor - 1, 1);
    --cursor;
    vtLeft(1);
    repaintFromCursor();
}

void LineEditor::doDelete() 
{
    if (cursor >= line.size()) 
        return;

    line.erase(cursor, 1);
    repaintFromCursor();
}

void LineEditor::killToEnd() 
{
    if (cursor >= line.size()) 
        return;
    line.erase(cursor, line.size() - cursor);
    vtEraseEol();
}

void LineEditor::killLine() 
{
    if (line.empty()) 
        return;
    vtLeft(cursor);
    vtEraseEol();
    line.clear();
    cursor = 0;
}

void LineEditor::killWord() 
{
    if (cursor == 0) 
        return;

    size_t end = cursor;

    while (cursor > 0 and line[cursor - 1] == ' ')  
        --cursor;

    while (cursor > 0 and line[cursor - 1] != ' ')  
        --cursor;

    size_t nDeleted = end - cursor;
    line.erase(cursor, nDeleted);
    vtLeft(nDeleted);
    repaintFromCursor();
}

// ------------------------------------------------------------------ cursor movement

void LineEditor::moveCursorLeft() 
{
    if (cursor == 0) 
        return;

    --cursor;
    vtLeft(1);
}

void LineEditor::moveCursorRight() 
{
    if (cursor >= line.size()) 
        return;

    ++cursor;
    vtRight(1);
}

void LineEditor::moveCursorHome() 
{
    if (cursor == 0) 
        return;
    vtLeft(cursor);
    cursor = 0;
}

void LineEditor::moveCursorEnd() 
{
    size_t remaining = line.size() - cursor;

    if (remaining == 0) 
        return;

    vtRight(remaining);
    cursor = line.size();
}

void LineEditor::onEnter() 
{
    if (out) 
        out->newline();

    if (history) 
        history->push(etl::string_view(line.c_str(), line.size()));

    complete = true;
}

void LineEditor::abortLine() 
{
    if (out) 
    { 
        out->write("^C"); 
        out->newline(); 
    }

    if (history) 
        history->resetCursor();

    line.clear();
    cursor   = 0;
    aborted  = true;
    complete = true;
}

void LineEditor::historyOlder() 
{
    if (not history) 
    return;
    const char* entry = history->older();
    if (entry) replaceDisplayedLine(entry);
}

void LineEditor::historyNewer() 
{
    if (not history) 
        return;

    const char* entry = history->newer();
    replaceDisplayedLine(entry ? entry : "");
}

void LineEditor::doTab() 
{
    if (not completeFunction or not out) 
        return;

    for (size_t i = 0; i < cursor; ++i)
    {
        if (line[i] == ' ') 
            return;
    }

    etl::string_view prefix(line.data(), cursor);
    if (prefix.size() < 2) 
        return;

    etl::string<Configuration::MAX_ARGUMENT_LENGTH> completed;
    if (not completeFunction(completeContext, prefix, completed)) 
        return;

    // Move terminal cursor back to start of the word
    vtLeft(cursor);

    // Build new line: completed + ' ' + rest of original line after cursor
    Line newLine;
    newLine.append(completed.data(), completed.size());
    newLine += ' ';
    newLine.append(line.c_str() + cursor, line.size() - cursor);
    line   = newLine;
    cursor = completed.size() + 1; // place cursor after the appended space

    // Repaint: write whole line from position 0, erase any leftover, step back to cursor
    out->write(line.c_str());
    vtEraseEol();
    size_t tail = line.size() - cursor;

    if (tail > 0) 
        vtLeft(tail);
}