#pragma once

/**
 * @file Configuration.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <cstddef>

#include <etl/string.h>

namespace cli2
{
    struct Configuration
    {
        // Command argument limits
        static constexpr size_t MAX_ARGUMENTS      = 16;
        static constexpr size_t MAX_ARGUMENT_LENGTH = 64;

        // Line editor
        static constexpr size_t MAX_LINE_LENGTH     = 256;

        // Command history (number of lines kept)
        static constexpr size_t MAX_HISTORY_ENTRIES = 16;

        // Program registry
        static constexpr size_t MAX_PROGRAMS        = 32;

        // Pipeline: maximum number of piped stages  (e.g. cmd | cmd | cmd)
        static constexpr size_t MAX_PIPE_STAGES     = 4;

        // Size of the in-memory buffer between two piped stages
        static constexpr size_t PIPE_BUFFER_SIZE    = 512;

        // Filesystem path length
        static constexpr size_t MAX_PATH_LENGTH     = 128;

        // Prompt string length
        static constexpr size_t MAX_PROMPT_LENGTH   = 48;

        // Maximum directory entries read by ls / tree
        static constexpr size_t MAX_DIR_ENTRIES     = 64;

        // Maximum options (flags) a single program can declare
        static constexpr size_t MAX_OPTIONS         = 8;
    };

    using Path = etl::string<Configuration::MAX_PATH_LENGTH>;
}