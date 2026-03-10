#include "History.hpp"

using namespace cli2::internal;

void History::push(etl::string_view line) 
{
    if (line.empty()) 
        return;

    // Skip if same as the most recent entry
    if (count > 0 and etl::string_view(buffer[newest()].c_str()) == line)
        return;

    head = (head + 1) % CAPACITY;
    buffer[head] = line;

    if (count < CAPACITY) 
        ++count;

    resetCursor();
}

void History::resetCursor() 
{
    cursor = INVALID;
}

const char* History::older() 
{
    if (count == 0) 
        return nullptr;

    if (cursor == INVALID)
        cursor = head;
    else
    {
        size_t oldest = (head + CAPACITY + 1 - count) % CAPACITY;

        if (cursor == oldest) 
            return nullptr;

        cursor = (cursor + CAPACITY - 1) % CAPACITY;
    }

    return buffer[cursor].c_str();
}

const char* History::newer() 
{
    if (cursor == INVALID) 
        return nullptr;

    if (cursor == head)
    {
        resetCursor();
        return nullptr;
    }

    cursor = (cursor + 1) % CAPACITY;
    return buffer[cursor].c_str();
}

void History::clear() 
{
    head  = 0;
    count = 0;
    resetCursor();
}
