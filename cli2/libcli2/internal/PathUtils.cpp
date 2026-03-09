/**
 * @file PathUtils.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/internal/PathUtils.hpp>
#include <cstring>
#include <algorithm>

namespace cli2::internal
{
    static size_t svCopy(char* dst, etl::string_view sv, size_t maxLen) noexcept
    {
        size_t n = etl::min(sv.size(), maxLen);
        ::memcpy(dst, sv.data(), n);
        dst[n] = '\0';
        return n;
    }

    void PathUtils::resolve(etl::string_view cwd,
                            etl::string_view input,
                            char*            result,
                            size_t           maxLen) noexcept
    {
        if (!result || maxLen == 0) return;

        if (!input.empty() && input[0] == '/')
        {
            // Absolute path – just normalise
            svCopy(result, input, maxLen - 1);
        }
        else
        {
            // Relative – append to cwd
            size_t cwdLen = svCopy(result, cwd, maxLen - 1);

            if (cwdLen > 0 && result[cwdLen - 1] != '/' && cwdLen < maxLen - 2)
            {
                result[cwdLen++] = '/';
                result[cwdLen]   = '\0';
            }

            size_t rem = maxLen - 1 - cwdLen;
            size_t n   = etl::min(input.size(), rem);
            ::memcpy(result + cwdLen, input.data(), n);
            result[cwdLen + n] = '\0';
        }

        normalise(result);
    }

    void PathUtils::normalise(char* path) noexcept
    {
        if (!path) return;

        const bool absolute = (path[0] == '/');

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

    void PathUtils::resolve(etl::string_view cwd,
                             etl::string_view input,
                             etl::istring&    result) noexcept
    {
        char tmp[Configuration::MAX_PATH_LENGTH];
        resolve(cwd, input, tmp, sizeof(tmp));
        result.assign(tmp, ::strlen(tmp));
    }

    etl::string_view PathUtils::basename(etl::string_view path) noexcept
    {
        if (path.empty()) return "";
        size_t lastSlash = etl::string_view::npos;
        for (size_t i = 0; i < path.size(); ++i)
            if (path[i] == '/') lastSlash = i;

        if (lastSlash == etl::string_view::npos) return path;
        return path.substr(lastSlash + 1);
    }

} // namespace cli2::internal
