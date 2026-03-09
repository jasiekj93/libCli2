#pragma once

/**
 * @file Info.hpp
 * @author Adrian Szczepanski
 * @date 04-03-2026
 */

#include <cstdint>
#include <cstddef>

#include <etl/span.h>
#include <etl/string.h>

namespace libcli2::filesystem
{
    static constexpr size_t MAX_NAME_LENGTH = 255;

    struct Info
    {
        enum class Type
        {
            FILE,
            DIRECTORY
        };

        Type type;
        size_t size;
        etl::string<MAX_NAME_LENGTH> name;
    };
}