#include "FileStream.hpp"

#include <etl/span.h>

using namespace cli2;

OutputFileStream::OutputFileStream(filesystem::File& file) 
    : file(file)
{
}

void OutputFileStream::putChar(char c)
{
    auto byte = static_cast<uint8_t>(c);
    file.write(etl::span<const uint8_t>(&byte, 1));
}

void OutputFileStream::flush() 
{
    file.sync();
}


InputFileStream::InputFileStream(filesystem::File& file) 
    : file(file)
{
}

bool InputFileStream::empty() const
{
    return (file.tell() >= file.getSize());
}

char InputFileStream::getChar()
{
    uint8_t byte = 0;
    file.read(etl::span<uint8_t>(&byte, 1));
    return static_cast<char>(byte);
}

char InputFileStream::peek() const
{
    if (empty()) 
        return '\0';

    uint8_t byte = 0;
    size_t pos = file.tell();

    file.read(etl::span<uint8_t>(&byte, 1));
    file.seek(pos, cli2::filesystem::File::Origin::BEGINNING);

    return static_cast<char>(byte);
}