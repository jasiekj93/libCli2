#pragma once

/**
 * @file PosixFilesystem.hpp
 * @brief POSIX (fopen/opendir) implementation of the libcli2 filesystem interfaces.
 */

#include <libcli2/filesystem/System.hpp>
#include <libcli2/filesystem/Directory.hpp>
#include <libcli2/filesystem/File.hpp>
#include <libcli2/Configuration.hpp>

#include <cstdio>     // FILE*
#include <dirent.h>   // DIR*

namespace posix
{
    // -----------------------------------------------------------------------
    // File handle — wraps FILE*
    // -----------------------------------------------------------------------
    class PosixFile : public libcli2::filesystem::File
    {
    public:
        PosixFile() = default;

        /** (Re-)initialise the slot for a new path. Called by PosixFilesystem. */
        void init(etl::string_view path) noexcept;

        // ---- File interface -----------------------------------------------
        etl::string_view getPath() override     { return path_; }

        bool   open(unsigned flags = READ_ONLY) override;
        void   close() override;
        bool   isOpen() override                { return fp_ != nullptr; }
        size_t getSize() override;
        bool   write(etl::span<const uint8_t> data) override;
        size_t read(etl::span<uint8_t> buf) override;
        bool   rewind() override;
        bool   sync() override;
        bool   seek(size_t offset, Origin origin) override;
        size_t tell() override;
        bool   truncate(size_t size) override;

        // ---- pool management ---------------------------------------------
        bool inUse = false;

    private:
        etl::string<cli2::Configuration::MAX_PATH_LENGTH> path_;
        FILE* fp_ = nullptr;
    };

    // -----------------------------------------------------------------------
    // Directory handle — wraps DIR*
    // -----------------------------------------------------------------------
    class PosixDirectory : public libcli2::filesystem::Directory
    {
    public:
        PosixDirectory() = default;

        /** (Re-)initialise the slot for a new path. Called by PosixFilesystem. */
        void init(etl::string_view path) noexcept;

        // ---- Directory interface ------------------------------------------
        etl::string_view getPath() override { return path_; }

        bool open() override;
        bool close() override;
        etl::optional<libcli2::filesystem::Info> read() override;
        bool   seek(size_t offset) override;
        size_t tell() override;
        bool   rewind() override;

        // ---- pool management ---------------------------------------------
        bool inUse = false;

    private:
        etl::string<cli2::Configuration::MAX_PATH_LENGTH> path_;
        DIR*  dir_ = nullptr;
        long  pos_ = 0;   // last telldir() result, cast of size_t <-> long
    };

    // -----------------------------------------------------------------------
    // Filesystem — manages handle pools, delegates to POSIX APIs
    // -----------------------------------------------------------------------
    class PosixFilesystem : public libcli2::filesystem::System
    {
    public:
        static constexpr size_t MAX_HANDLES = 8;

        libcli2::filesystem::File*      createFileHandle(etl::string_view path) override;
        libcli2::filesystem::Directory* createDirectoryHandle(etl::string_view path) override;

        bool mount()  override { return true;  }
        bool unmount() override { return true;  }
        bool format() override { return false; }

        bool remove(etl::string_view path) override;
        bool rename(etl::string_view oldPath, etl::string_view newPath) override;
        bool mkdir(etl::string_view path) override;

        etl::optional<libcli2::filesystem::Info> getInfo(etl::string_view path) override;

        size_t getAllocatedBlocks() override;
        size_t getBlockCount() override;

    private:
        PosixFile      filePool_[MAX_HANDLES];
        PosixDirectory dirPool_[MAX_HANDLES];

        /** Null-terminate path into a stack buffer, return false if it didn't fit. */
        static bool toStr(etl::string_view sv, char* buf, size_t bufSize) noexcept;
    };

} // namespace posix
