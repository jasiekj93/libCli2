#pragma once

/**
 * @file FileStream.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/OutputStream.hpp>
#include <libcli2/InputStream.hpp>
#include <libcli2/filesystem/File.hpp>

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
        explicit OutputFileStream(filesystem::File&);

        virtual ~OutputFileStream() = default;

        void putChar(char c) override;
        void flush()   override;

    private:
        cli2::filesystem::File& file;
    };

    /**
     * @brief Abstract base for file-backed input streams.
     */
    class InputFileStream : public InputStream
    {
    public:
        explicit InputFileStream(filesystem::File&); 

        virtual ~InputFileStream() = default;

        bool empty() const override;
        char getChar() override;
        char peek() const override;

    private:
        cli2::filesystem::File& file;
    };
}