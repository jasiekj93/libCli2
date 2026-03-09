/**
 * @file FileStream.cpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/FileStream.hpp>
#include <etl/span.h>

namespace cli2
{
    // ------------------------------------------------------------------ OutputFileStream

    void OutputFileStream::putChar(char c)
    {
        auto byte = static_cast<uint8_t>(c);
        file_.write(etl::span<const uint8_t>(&byte, 1));
    }

    void OutputFileStream::flush() noexcept
    {
        file_.sync();
    }

    // ------------------------------------------------------------------ InputFileStream

    bool InputFileStream::empty() const
    {
        return file_.tell() >= file_.getSize();
    }

    char InputFileStream::getChar()
    {
        uint8_t byte = 0;
        file_.read(etl::span<uint8_t>(&byte, 1));
        return static_cast<char>(byte);
    }

    char InputFileStream::peek() const
    {
        if (empty()) return '\0';
        uint8_t byte = 0;
        size_t pos = file_.tell();
        file_.read(etl::span<uint8_t>(&byte, 1));
        file_.seek(pos, libcli2::filesystem::File::Origin::BEGGINING);
        return static_cast<char>(byte);
    }

} // namespace cli2
