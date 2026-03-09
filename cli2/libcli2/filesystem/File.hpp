#pragma once

/**
 * @file File.hpp
 * @author Adrian Szczepanski
 * @date 04-03-2026
 */

#include <cstdint>
#include <cstddef>

#include <etl/span.h>
#include <etl/string.h>

namespace libcli2::filesystem
{
    class File
    {
    public:
        enum class Origin
        {
            BEGGINING,
            CURRENT,
            END
        };

        enum Flags : unsigned
        {
            READ_ONLY   = 1,
            WRITE_ONLY  = 2,
            READ_WRITE  = 3,
            CREATE      = 0x100,
            EXCLUSIVE   = 0x200,      // Fail if a file already exists
            TRUNCATE    = 0x400,      // Truncate the existing file to zero size
            APPEND      = 0x800,      // Move to end of file on every write
        };

        virtual ~File() = default;

        virtual etl::string_view getPath() = 0;

        virtual bool open(unsigned flags = READ_ONLY) = 0;
        virtual void close() = 0;

        virtual bool isOpen() = 0;
        virtual size_t getSize() = 0;

        /**
         * @brief Try to write to the file
         */
        virtual bool write(etl::span<const uint8_t>) = 0;

        /**
         * @brief Try to read from file
         * 
         * @return size_t - bytes read
         */
        virtual size_t read(etl::span<uint8_t>) = 0;

        /**
         * @brief Change the position of the file to the beggining of the file
         * 
         */
        virtual bool rewind() = 0;

        /**
         * @brief Try to synchronize the content with the disk
         * 
         */
        virtual bool sync() = 0;

        /**
         * @brief Change position of the file
         */
        virtual bool seek(size_t offset, Origin) = 0;

        /**
         * @brief Get position of the file
         * 
         * @return size_t offset of the file
         */
        virtual size_t tell() = 0;

        /**
         * @brief Truncates the size of the file to the specified size
         * 
         * @param size specifed size of the file
         */
        virtual bool truncate(size_t size) = 0;
    };
}