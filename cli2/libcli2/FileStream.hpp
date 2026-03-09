#pragma once

/**
 * @file FileStream.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/filesystem/File.hpp>
#include <libcli2/OutputStream.hpp>
#include <libcli2/InputStream.hpp>

namespace cli2
{
    /**
     * @brief Abstract base for file-backed output streams.
     *        The user may subclass this if special handling is needed,
     *        but for redirect (>) the terminal uses the concrete
     *        cli2::internal::FileOutputStreamImpl found in
     *        libcli2/internal/FileOutputStream.hpp.
     */
    class OutputFileStream : public OutputStream
    {
    public:
        explicit OutputFileStream(libcli2::filesystem::File& file) noexcept
            : file_(file) {}

        virtual ~OutputFileStream() = default;

        void putChar(char c) override
        {
            auto byte = static_cast<uint8_t>(c);
            file_.write(etl::span<const uint8_t>(&byte, 1));
        }

    private:
        libcli2::filesystem::File& file_;
    };

    /**
     * @brief Abstract base for file-backed input streams.
     */
    class InputFileStream : public InputStream
    {
    public:
        explicit InputFileStream(libcli2::filesystem::File& file) noexcept
            : file_(file) {}

        virtual ~InputFileStream() = default;

        bool empty() const override
        {
            // File position at or beyond size → no more data
            return file_.tell() >= file_.getSize();
        }

        char getChar() override
        {
            uint8_t byte = 0;
            file_.read(etl::span<uint8_t>(&byte, 1));
            return static_cast<char>(byte);
        }

    private:
        libcli2::filesystem::File& file_;
    };
}