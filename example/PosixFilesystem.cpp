/**
 * @file PosixFilesystem.cpp
 * @brief POSIX implementation of the libcli2 filesystem interfaces.
 */

#include "PosixFilesystem.hpp"

#include <libcli2/filesystem/Info.hpp>

#include <cstring>
#include <cstdlib>
#include <algorithm>

#include <fcntl.h>       // open(), O_RDONLY ...
#include <unistd.h>      // close(), ftruncate(), unlink(), rmdir()
#include <dirent.h>      // opendir(), readdir(), closedir()
#include <sys/stat.h>    // stat(), mkdir()
#include <sys/statvfs.h> // statvfs()

using namespace libcli2::filesystem;

namespace posix
{
    // -----------------------------------------------------------------------
    // Helpers
    // -----------------------------------------------------------------------

    bool PosixFilesystem::toStr(etl::string_view sv, char* buf, size_t bufSize) noexcept
    {
        size_t n = std::min(sv.size(), bufSize - 1);
        std::memcpy(buf, sv.data(), n);
        buf[n] = '\0';
        return sv.size() < bufSize;
    }

    // -----------------------------------------------------------------------
    // PosixFile
    // -----------------------------------------------------------------------

    void PosixFile::init(etl::string_view path) noexcept
    {
        path_.assign(path.data(), path.size());
        fp_   = nullptr;
        inUse = true;
    }

    bool PosixFile::open(unsigned flags)
    {
        if (fp_) return false; // already open

        char buf[cli2::Configuration::MAX_PATH_LENGTH];
        size_t n = std::min(path_.size(), sizeof(buf) - 1u);
        std::memcpy(buf, path_.data(), n);
        buf[n] = '\0';

        // Derive POSIX open() flags
        int posixFlags = 0;
        const int rwBits = static_cast<int>(flags & 3u);
        if (rwBits == 3)      posixFlags = O_RDWR;
        else if (rwBits == 2) posixFlags = O_WRONLY;
        else                  posixFlags = O_RDONLY;

        if (flags & CREATE)    posixFlags |= O_CREAT;
        if (flags & TRUNCATE)  posixFlags |= O_TRUNC;
        if (flags & EXCLUSIVE) posixFlags |= O_EXCL;
        if (flags & APPEND)    posixFlags |= O_APPEND;

        int fd = ::open(buf, posixFlags, 0666);
        if (fd < 0) return false;

        // Derive fdopen mode string — must match the actual access mode
        const char* mode;
        if (rwBits == 3)
        {
            if (flags & APPEND)   mode = "a+b";
            else if (flags & TRUNCATE) mode = "w+b";
            else                       mode = "r+b";
        }
        else if (rwBits == 2)
        {
            mode = (flags & APPEND) ? "ab" : "wb";
        }
        else
        {
            mode = "rb";
        }

        fp_ = ::fdopen(fd, mode);
        if (!fp_) { ::close(fd); return false; }
        return true;
    }

    void PosixFile::close()
    {
        if (fp_) { std::fclose(fp_); fp_ = nullptr; }
        inUse = false;
    }

    size_t PosixFile::getSize()
    {
        if (!fp_) return 0;
        long cur = std::ftell(fp_);
        std::fseek(fp_, 0, SEEK_END);
        long size = std::ftell(fp_);
        std::fseek(fp_, cur, SEEK_SET);
        return static_cast<size_t>(size < 0 ? 0 : size);
    }

    bool PosixFile::write(etl::span<const uint8_t> data)
    {
        if (!fp_) return false;
        return std::fwrite(data.data(), 1, data.size(), fp_) == data.size();
    }

    size_t PosixFile::read(etl::span<uint8_t> buf)
    {
        if (!fp_) return 0;
        return std::fread(buf.data(), 1, buf.size(), fp_);
    }

    bool PosixFile::rewind()
    {
        if (!fp_) return false;
        std::rewind(fp_);
        return true;
    }

    bool PosixFile::sync()
    {
        if (!fp_) return false;
        return std::fflush(fp_) == 0;
    }

    bool PosixFile::seek(size_t offset, Origin origin)
    {
        if (!fp_) return false;
        int whence;
        switch (origin)
        {
            case Origin::CURRENT: whence = SEEK_CUR; break;
            case Origin::END:     whence = SEEK_END; break;
            default:              whence = SEEK_SET; break;
        }
        return std::fseek(fp_, static_cast<long>(offset), whence) == 0;
    }

    size_t PosixFile::tell()
    {
        if (!fp_) return 0;
        long pos = std::ftell(fp_);
        return static_cast<size_t>(pos < 0 ? 0 : pos);
    }

    bool PosixFile::truncate(size_t size)
    {
        if (!fp_) return false;
        return ::ftruncate(::fileno(fp_), static_cast<off_t>(size)) == 0;
    }

    // -----------------------------------------------------------------------
    // PosixDirectory
    // -----------------------------------------------------------------------

    void PosixDirectory::init(etl::string_view path) noexcept
    {
        path_.assign(path.data(), path.size());
        dir_  = nullptr;
        pos_  = 0;
        inUse = true;
    }

    bool PosixDirectory::open()
    {
        if (dir_) return false;
        char buf[cli2::Configuration::MAX_PATH_LENGTH];
        size_t n = std::min(path_.size(), sizeof(buf) - 1u);
        std::memcpy(buf, path_.data(), n);
        buf[n] = '\0';

        dir_ = ::opendir(buf);
        return dir_ != nullptr;
    }

    bool PosixDirectory::close()
    {
        if (dir_) { ::closedir(dir_); dir_ = nullptr; }
        inUse = false;
        return true;
    }

    etl::optional<Info> PosixDirectory::read()
    {
        if (!dir_) return etl::nullopt;

        dirent* entry = ::readdir(dir_);
        if (!entry) return etl::nullopt;

        // Build full path to stat the entry
        char full[cli2::Configuration::MAX_PATH_LENGTH + libcli2::filesystem::MAX_NAME_LENGTH + 2];
        std::snprintf(full, sizeof(full), "%.*s/%s",
                      static_cast<int>(path_.size()), path_.data(),
                      entry->d_name);

        struct stat st{};
        if (::stat(full, &st) != 0) return etl::nullopt;

        Info info;
        info.name.assign(entry->d_name, std::strlen(entry->d_name));
        info.size = static_cast<size_t>(st.st_size);
        info.type = S_ISDIR(st.st_mode) ? Info::Type::DIRECTORY : Info::Type::FILE;
        return info;
    }

    bool PosixDirectory::seek(size_t offset)
    {
        if (!dir_) return false;
        ::seekdir(dir_, static_cast<long>(offset));
        pos_ = static_cast<long>(offset);
        return true;
    }

    size_t PosixDirectory::tell()
    {
        if (!dir_) return 0;
        pos_ = ::telldir(dir_);
        return static_cast<size_t>(pos_);
    }

    bool PosixDirectory::rewind()
    {
        if (!dir_) return false;
        ::rewinddir(dir_);
        return true;
    }

    // -----------------------------------------------------------------------
    // PosixFilesystem
    // -----------------------------------------------------------------------

    libcli2::filesystem::File* PosixFilesystem::createFileHandle(etl::string_view path)
    {
        for (auto& slot : filePool_)
        {
            if (!slot.inUse)
            {
                slot.init(path);
                return &slot;
            }
        }
        return nullptr;
    }

    libcli2::filesystem::Directory* PosixFilesystem::createDirectoryHandle(etl::string_view path)
    {
        for (auto& slot : dirPool_)
        {
            if (!slot.inUse)
            {
                slot.init(path);
                return &slot;
            }
        }
        return nullptr;
    }

    bool PosixFilesystem::remove(etl::string_view path)
    {
        char buf[cli2::Configuration::MAX_PATH_LENGTH];
        if (!toStr(path, buf, sizeof(buf))) return false;
        return ::remove(buf) == 0;
    }

    bool PosixFilesystem::rename(etl::string_view oldPath, etl::string_view newPath)
    {
        char old_[cli2::Configuration::MAX_PATH_LENGTH];
        char new_[cli2::Configuration::MAX_PATH_LENGTH];
        if (!toStr(oldPath, old_, sizeof(old_))) return false;
        if (!toStr(newPath, new_, sizeof(new_))) return false;
        return ::rename(old_, new_) == 0;
    }

    bool PosixFilesystem::mkdir(etl::string_view path)
    {
        char buf[cli2::Configuration::MAX_PATH_LENGTH];
        if (!toStr(path, buf, sizeof(buf))) return false;
        return ::mkdir(buf, 0755) == 0;
    }

    etl::optional<Info> PosixFilesystem::getInfo(etl::string_view path)
    {
        char buf[cli2::Configuration::MAX_PATH_LENGTH];
        if (!toStr(path, buf, sizeof(buf))) return etl::nullopt;

        struct stat st{};
        if (::stat(buf, &st) != 0) return etl::nullopt;

        // Extract last component as name
        const char* name = std::strrchr(buf, '/');
        name = (name && name[1]) ? name + 1 : buf;

        Info info;
        info.name.assign(name, std::strlen(name));
        info.size = static_cast<size_t>(st.st_size);
        info.type = S_ISDIR(st.st_mode) ? Info::Type::DIRECTORY : Info::Type::FILE;
        return info;
    }

    size_t PosixFilesystem::getAllocatedBlocks()
    {
        struct statvfs vfs{};
        if (::statvfs("/", &vfs) != 0) return 0;
        return static_cast<size_t>(vfs.f_blocks - vfs.f_bfree);
    }

    size_t PosixFilesystem::getBlockCount()
    {
        struct statvfs vfs{};
        if (::statvfs("/", &vfs) != 0) return 0;
        return static_cast<size_t>(vfs.f_blocks);
    }

} // namespace posix
