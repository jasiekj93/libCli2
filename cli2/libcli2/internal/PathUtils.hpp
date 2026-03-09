#pragma once

/**
 * @file PathUtils.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 *
 * Embedded-friendly path manipulation utilities.
 * No heap, no STL – plain char arrays and pointer arithmetic.
 */

#include <libcli2/Configuration.hpp>
#include <etl/string_view.h>
#include <etl/string.h>
#include <cstddef>

namespace cli2::internal
{
    class PathUtils
    {
    public:
        /**
         * @brief Resolve 'input' relative to 'cwd' into a char buffer.
         *        Does not access the filesystem.
         */
        static void resolve(etl::string_view cwd,
                            etl::string_view input,
                            char*            result,
                            size_t           maxLen) noexcept;

        /**
         * @brief Resolve 'input' relative to 'cwd' into an etl::string.
         *        Convenience overload – no manual buffer sizing needed.
         */
        static void resolve(etl::string_view cwd,
                            etl::string_view input,
                            etl::istring&    result) noexcept;

        /**
         * @brief Normalise a path in-place: collapse //, resolve . and ..
         */
        static void normalise(char* path) noexcept;

        /** Return a string_view pointing to the basename part of a path. */
        static etl::string_view basename(etl::string_view path) noexcept;
    };

} // namespace cli2::internal
