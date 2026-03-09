#pragma once

/**
 * @file System.hpp
 * @author Adrian Szczepanski
 * @date 04-03-2026
 */

#include <cstdint>
#include <cstddef>

#include <etl/span.h>
#include <etl/string.h>
#include <etl/optional.h>

#include <libcli2/filesystem/Info.hpp>
#include <libcli2/filesystem/Directory.hpp>
#include <libcli2/filesystem/File.hpp>

namespace libcli2::filesystem
{
    class System
    {
    public:
        virtual ~System() = default;

        virtual File* createFileHandle(etl::string_view path) = 0;
        virtual Directory* createDirectoryHandle(etl::string_view path) = 0;

        virtual bool mount() = 0;
        virtual bool unmount() = 0;
        virtual bool format() = 0;

        virtual bool remove(etl::string_view path) = 0;
        virtual bool rename(etl::string_view oldPath, etl::string_view newPath) = 0;

        virtual bool mkdir(etl::string_view path) = 0;

        virtual etl::optional<Info> getInfo(etl::string_view path) = 0;

        virtual size_t getAllocatedBlocks() = 0;
        virtual size_t getBlockCount() = 0; 
    };
}