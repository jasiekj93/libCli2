/**
 * @file History.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/internal/History.hpp>

namespace cli2::internal
{
    void History::push(etl::string_view line) noexcept
    {
        if (line.empty()) return;

        // Skip if same as the most recent entry
        if (count_ > 0 && etl::string_view(buf_[newest()].c_str()) == line)
            return;

        head_ = (head_ + 1) % CAPACITY;
        buf_[head_] = line;
        if (count_ < CAPACITY) ++count_;
        resetCursor();
    }

    void History::resetCursor() noexcept
    {
        cursor_ = INVALID;
    }

    const char* History::older() noexcept
    {
        if (count_ == 0) return nullptr;
        if (cursor_ == INVALID)
        {
            cursor_ = head_;
        }
        else
        {
            size_t oldest = (head_ + CAPACITY + 1 - count_) % CAPACITY;
            if (cursor_ == oldest) return nullptr;
            cursor_ = (cursor_ + CAPACITY - 1) % CAPACITY;
        }
        return buf_[cursor_].c_str();
    }

    const char* History::newer() noexcept
    {
        if (cursor_ == INVALID) return nullptr;
        if (cursor_ == head_)
        {
            resetCursor();
            return nullptr;
        }
        cursor_ = (cursor_ + 1) % CAPACITY;
        return buf_[cursor_].c_str();
    }

    void History::clear() noexcept
    {
        head_  = 0;
        count_ = 0;
        resetCursor();
    }

} // namespace cli2::internal
