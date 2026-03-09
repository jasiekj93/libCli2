#pragma once

/**
 * @file History.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 *
 * Circular command-history ring buffer.
 * Navigate with older() (↑) and newer() (↓), just like bash.
 */

#include <libcli2/Configuration.hpp>
#include <etl/string.h>
#include <etl/array.h>
#include <cstring>

namespace cli2::internal
{
    class History
    {
    public:
        using Line = etl::string<Configuration::MAX_LINE_LENGTH>;

        /** Add a line to history.  Ignores empty lines and consecutive duplicates. */
        void push(const char* line) noexcept
        {
            if (!line || line[0] == '\0') return;

            // Skip if same as the most recent entry
            if (count_ > 0 && buf_[newest()].c_str() == etl::string_view(line))
                return;

            head_ = (head_ + 1) % CAPACITY;
            buf_[head_] = line;
            if (count_ < CAPACITY) ++count_;
            resetCursor();
        }

        /** Reset navigation cursor to "after newest" position. */
        void resetCursor() noexcept { cursor_ = INVALID; }

        bool navigating() const noexcept { return cursor_ != INVALID; }

        /**
         * @brief Step toward older entries (↑).
         * @return Pointer to the entry, or nullptr when already at the oldest.
         */
        const char* older() noexcept
        {
            if (count_ == 0) return nullptr;
            if (cursor_ == INVALID)
            {
                cursor_ = head_; // start at newest
            }
            else
            {
                size_t oldest = (head_ + CAPACITY + 1 - count_) % CAPACITY;
                if (cursor_ == oldest) return nullptr; // already at oldest
                cursor_ = (cursor_ + CAPACITY - 1) % CAPACITY;
            }
            return buf_[cursor_].c_str();
        }

        /**
         * @brief Step toward newer entries (↓).
         * @return Pointer to the entry, or nullptr when past the newest.
         */
        const char* newer() noexcept
        {
            if (cursor_ == INVALID) return nullptr;
            if (cursor_ == head_)
            {
                resetCursor();
                return nullptr; // back to blank line
            }
            cursor_ = (cursor_ + 1) % CAPACITY;
            return buf_[cursor_].c_str();
        }

        size_t size()  const noexcept { return count_; }
        void   clear() noexcept { head_ = 0; count_ = 0; resetCursor(); }

    private:
        static constexpr size_t CAPACITY = Configuration::MAX_HISTORY_ENTRIES;
        static constexpr size_t INVALID  = SIZE_MAX;

        etl::array<Line, CAPACITY> buf_;
        size_t head_   = 0;
        size_t count_  = 0;
        size_t cursor_ = INVALID;

        size_t newest() const noexcept { return head_; }
    };

} // namespace cli2::internal
