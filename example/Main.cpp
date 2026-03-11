/**
 * @file Main.cpp
 * @author Adrian Szczepanski
 * @date 2026-03-09
 *
 * Example showing libcli2 connected to a real UART terminal.
 *
 * Usage:
 *   ./example /dev/ttyUSB0
 *
 * The POSIX filesystem (fopen / opendir) is mounted and exposes the
 * host filesystem to the CLI programs (ls, cat, rm, …).
 */

#include <iostream>
#include <stdexcept>

#include "SerialImpl.hpp"
#include "PosixFilesystem.hpp"

#include <libcli2/OutputStream.hpp>
#include <libcli2/Factory.hpp>
#include <libcli2/Programs.hpp>

// ---------------------------------------------------------------------------
// Adaptor: forwards putChar() → SerialImpl::write()
// ---------------------------------------------------------------------------
class SerialOutputStream : public cli2::OutputStream
{
public:
    explicit SerialOutputStream(SerialImpl& serial) noexcept
        : serial(serial) {}

    void putChar(char c) override
    {
        serial.write(reinterpret_cast<const unsigned char*>(&c), 1);
    }

private:
    SerialImpl& serial;
};

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------
int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cerr << "Usage: " << argv[0] << " </dev/ttyX>\n";
        return 1;
    }

    // ----- hardware layer -----------------------------------------------
    SerialImpl         serial(argv[1]);
    SerialOutputStream out(serial);

    // ----- filesystem ---------------------------------------------------
    posix::PosixFilesystem fs;

    // ----- terminal -----------------------------------------------------
    auto terminal = cli2::Factory::createTerminal(out);
    terminal->setFilesystem(fs);
    terminal->setPrompt("cli2$ ");

    // ----- programs -----------------------------------------------------
    cli2::programs::Cat cat;
    cli2::programs::Ed ed(terminal.get());
    cli2::programs::Format format;
    cli2::programs::Hexdump hexdump;
    cli2::programs::Hexed hexed(terminal.get());
    cli2::programs::Ls ls;
    cli2::programs::Man man(terminal.get());
    cli2::programs::Mkdir mkdir;
    cli2::programs::Mount mount;
    cli2::programs::Nl nl;
    cli2::programs::Pwd pwd;
    cli2::programs::Rm rm;
    cli2::programs::Rmdir rmdir;
    cli2::programs::Touch touch;
    cli2::programs::Tree tree;
    cli2::programs::Truncate truncate;
    cli2::programs::Wc wc;
    cli2::programs::Cp cp;
    cli2::programs::Mv mv;
    cli2::programs::Crc32 crc32;

    terminal->addProgram(cat);
    terminal->addProgram(ed);
    terminal->addProgram(format);
    terminal->addProgram(hexdump);
    terminal->addProgram(hexed);
    terminal->addProgram(ls);
    terminal->addProgram(man);
    terminal->addProgram(mkdir);
    terminal->addProgram(mount);
    terminal->addProgram(nl);
    terminal->addProgram(pwd);
    terminal->addProgram(rm);
    terminal->addProgram(rmdir);
    terminal->addProgram(touch);
    terminal->addProgram(tree);
    terminal->addProgram(truncate);
    terminal->addProgram(wc);
    terminal->addProgram(cp);
    terminal->addProgram(mv);
    terminal->addProgram(crc32);

    // ----- start (prints first prompt) ----------------------------------
    terminal->start();

    // ----- main loop ----------------------------------------------------
    while (true)
    {
        auto bytes = serial.read();
        for (unsigned char byte : bytes)
            terminal->processChar(static_cast<char>(byte));
    }

    return 0;
}

