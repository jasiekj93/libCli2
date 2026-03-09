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
#include <etl/string_view.h>
#include <etl/array.h>

namespace cli2::internal
{
    class History
    {
    public:
        using Line = etl::string<Configuration::MAX_LINE_LENGTH>;

        /** Add a line to history.  Ignores empty lines and consecutive duplicates. */
        void push(etl::string_view line) noexcept;

        /** Reset navigation cursor to "after newest" position. */
        void resetCursor() noexcept;

        bool navigating() const noexcept { return cursor_ != INVALID; }

        /**
         * @brief Step toward older entries (↑).
         * @return Pointer to the entry, or nullptr when already at the oldest.
         */
        const char* older() noexcept;

        /**
         * @brief Step toward newer entries (↓).
         * @return Pointer to the entry, or nullptr when past the newest.
         */
        const char* newer() noexcept;

        size_t size()  const noexcept { return count_; }
        void   clear() noexcept;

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
