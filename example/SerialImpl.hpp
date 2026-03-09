#pragma once

/**
 * @file SerialImpl.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <vector>
#include <string>

class SerialImpl 
{
public:
    static constexpr auto BUFFER_SIZE = 1024;

    SerialImpl(std::string_view dev);
    ~SerialImpl();

    void write(const unsigned char*, size_t);
    std::vector<unsigned char> read();

protected:
    void setParameters();

private:
    int handle;
    std::string_view name;
    unsigned char buffer[BUFFER_SIZE];
};