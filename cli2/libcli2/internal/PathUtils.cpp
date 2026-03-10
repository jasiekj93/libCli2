#include "PathUtils.hpp"

#include <cstring>
#include <algorithm>

using namespace cli2::internal;

static size_t stringViewCopy(char* destination, etl::string_view string, size_t maxLength) 
{
    size_t length = etl::min(string.size(), maxLength);

    ::memcpy(destination, string.data(), length);
    destination[length] = '\0';
    return length;
}

void PathUtils::resolve(etl::string_view cwd,
                    etl::string_view input,
                    char* result,
                    size_t maxLength) 
{
    if (not result or maxLength == 0) 
        return;

    if (not input.empty() and input[0] == '/')
    {
        // Absolute path – just normalise
        stringViewCopy(result, input, maxLength - 1);
    }
    else
    {
        // Relative – append to cwd
        size_t cwdLength = stringViewCopy(result, cwd, maxLength - 1);

        if (cwdLength > 0 and 
            result[cwdLength - 1] != '/' and 
            cwdLength < maxLength - 2)
        {
            result[cwdLength++] = '/';
            result[cwdLength]   = '\0';
        }

        size_t remaining = maxLength - 1 - cwdLength;
        size_t length = etl::min(input.size(), remaining);
        ::memcpy(result + cwdLength, input.data(), length);
        result[cwdLength + length] = '\0';
    }

    normalise(result);
}

void PathUtils::normalise(char* path) 
{
    if (not path) 
        return;

    const bool absolute = (path[0] == '/');

    static char pathBuffer[Configuration::MAX_PATH_LENGTH];
    ::strncpy(pathBuffer, path, sizeof(pathBuffer) - 1);
    pathBuffer[sizeof(pathBuffer) - 1] = '\0';

    const char* segments[Configuration::MAX_PATH_LENGTH / 2];
    uint8_t segmentCount = 0;

    char* token = pathBuffer;
    while (*token)
    {
        while (*token == '/') 
            ++token;

        if (not *token) 
            break;

        char* end = token;

        while (*end and *end != '/') 
            ++end;

        const bool atEnd = (*end == '\0');
        *end = '\0';

        if (::strcmp(token, ".") == 0)
        {
            // skip
        }
        else if (::strcmp(token, "..") == 0)
        {
            if (segmentCount > 0) --segmentCount;
        }
        else
        {
            segments[segmentCount++] = token;
        }

        token = atEnd ? end : end + 1;
    }

    size_t position = 0;

    if (absolute) 
        path[position++] = '/';

    for (uint8_t i = 0; i < segmentCount; ++i)
    {
        if (i > 0) 
            path[position++] = '/';

        size_t len = ::strlen(segments[i]);
        ::memcpy(path + position, segments[i], len);
        position += len;
    }

    if (position == 0) 
        path[position++] = '/';

    path[position] = '\0';
}

void PathUtils::resolve(etl::string_view cwd,
                    etl::string_view input,
                    etl::istring& result) 
{
    char buffer[Configuration::MAX_PATH_LENGTH];
    resolve(cwd, input, buffer, sizeof(buffer));
    result.assign(buffer, ::strlen(buffer));
}

etl::string_view PathUtils::basename(etl::string_view path) 
{
    if (path.empty()) 
        return "";

    size_t lastSlash = etl::string_view::npos;

    for (size_t i = 0; i < path.size(); ++i)
    {
        if (path[i] == '/') 
            lastSlash = i;
    }

    if (lastSlash == etl::string_view::npos) 
        return path;

    return path.substr(lastSlash + 1);
}
