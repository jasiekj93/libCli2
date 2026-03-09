#pragma once

/**
 * @file Directory.hpp
 * @author Adrian Szczepanski
 * @date 04-03-2026
 */

#include <cstdint>
#include <cstddef>

#include <etl/span.h>
#include <etl/string.h>
#include <etl/optional.h>

#include <libkaszub/mcu/mb/filesystem/Info.hpp>

namespace libcli2::filesystem
{
    class Directory
    {
    public:
        virtual ~Directory() = default;

        virtual etl::string_view getPath() = 0;

        virtual bool open() = 0;
        virtual bool close() = 0;

        /**
         * @brief Read the info about the node of directory and moves to the next if exist.
         *          To read the content of directory call this function until returns etl::nullopt.
         * 
         * @return etl::optional<Info> Info about content of directory
         */
        virtual etl::optional<Info> read() = 0;

        virtual bool seek(size_t offset) = 0;
        virtual size_t tell() = 0;

        /**
         * @brief Change the position of the directory to the beggining of the direcotry
         * 
         */
        virtual bool rewind() = 0;
    };
}

