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
#include <cstring>
#include <cstddef>

namespace cli2::internal
{
    class PathUtils
    {
    public:
        /**
         * @brief Resolve 'input' relative to 'cwd' into 'result'.
         *        Does not access the filesystem.
         */
        static void resolve(const char* cwd,
                            const char* input,
                            char*       result,
                            size_t      maxLen) noexcept
        {
            if (!cwd || !input || !result || maxLen == 0) return;

            if (input[0] == '/')
            {
                // Absolute path – just normalise
                ::strncpy(result, input, maxLen - 1);
                result[maxLen - 1] = '\0';
            }
            else
            {
                // Relative – append to cwd
                ::strncpy(result, cwd, maxLen - 1);
                result[maxLen - 1] = '\0';

                size_t cwdLen = ::strlen(result);
                if (cwdLen > 0 && result[cwdLen - 1] != '/' && cwdLen < maxLen - 2)
                {
                    result[cwdLen++] = '/';
                    result[cwdLen]   = '\0';
                }
                ::strncat(result, input, maxLen - ::strlen(result) - 1);
            }

            normalise(result);
        }

        /**
         * @brief Normalise a path in-place: collapse //, resolve . and ..
         */
        static void normalise(char* path) noexcept
        {
            if (!path) return;

            bool absolute = (path[0] == '/');

            // Tokenise into segments
            static char tmp[Configuration::MAX_PATH_LENGTH];
            ::strncpy(tmp, path, sizeof(tmp) - 1);
            tmp[sizeof(tmp) - 1] = '\0';

            const char* segs[Configuration::MAX_PATH_LENGTH / 2];
            uint8_t nSeg = 0;

            char* tok = tmp;
            while (*tok)
            {
                while (*tok == '/') ++tok;
                if (!*tok) break;
                char* end = tok;
                while (*end && *end != '/') ++end;
                const bool atEnd = (*end == '\0');
                *end = '\0';

                if (::strcmp(tok, ".") == 0)
                {
                    // skip
                }
                else if (::strcmp(tok, "..") == 0)
                {
                    if (nSeg > 0) --nSeg;
                }
                else
                {
                    segs[nSeg++] = tok;
                }
                tok = atEnd ? end : end + 1;
            }

            // Rebuild
            size_t pos = 0;
            if (absolute) path[pos++] = '/';
            for (uint8_t i = 0; i < nSeg; ++i)
            {
                if (i > 0) path[pos++] = '/';
                size_t len = ::strlen(segs[i]);
                ::memcpy(path + pos, segs[i], len);
                pos += len;
            }
            if (pos == 0) path[pos++] = '/';
            path[pos] = '\0';
        }

        /** Return pointer to the basename part of a path. */
        static const char* basename(const char* path) noexcept
        {
            if (!path) return "";
            const char* last = path;
            for (const char* p = path; *p; ++p)
                if (*p == '/') last = p + 1;
            return last;
        }
    };

} // namespace cli2::internal
