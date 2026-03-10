#pragma once

/**
 * @file History.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 *
 * Circular command-history ring buffer.
 * Navigate with older() (↑) and newer() (↓), just like bash.
 */

#include <etl/string.h>
#include <etl/string_view.h>
#include <etl/array.h>

#include <libcli2/Configuration.hpp>

namespace cli2::internal
{
    class History
    {
    public:
        using Line = etl::string<Configuration::MAX_LINE_LENGTH>;

        /** Add a line to history.  Ignores empty lines and consecutive duplicates. */
        void push(etl::string_view line);

        /** Reset navigation cursor to "after newest" position. */
        void resetCursor();

        inline bool navigating() const { return cursor != INVALID; }

        /**
         * @brief Step toward older entries (↑).
         * @return Pointer to the entry, or nullptr when already at the oldest.
         */
        const char* older();

        /**
         * @brief Step toward newer entries (↓).
         * @return Pointer to the entry, or nullptr when past the newest.
         */
        const char* newer();

        inline size_t size() const { return count; }
        void clear();

    private:
        static constexpr size_t CAPACITY = Configuration::MAX_HISTORY_ENTRIES;
        static constexpr size_t INVALID  = SIZE_MAX;

        etl::array<Line, CAPACITY> buffer;
        size_t head = 0;
        size_t count = 0;
        size_t cursor = INVALID;

        size_t newest() const  { return head; }
    };

} // namespace cli2::internal
