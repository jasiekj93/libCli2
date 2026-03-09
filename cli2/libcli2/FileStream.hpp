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
    class OutputFileStream : public OutputStream
    {
    public:
        virtual ~OutputFileStream() = default;
    };

    class InputFileStream : public InputStream
    {
    public:
        virtual ~InputFileStream() = default;
    };
}