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
#include <libcli2/internal/TerminalImpl.hpp>
#include <libcli2/programs/AllPrograms.hpp>

// ---------------------------------------------------------------------------
// Adaptor: forwards putChar() → SerialImpl::write()
// ---------------------------------------------------------------------------
class SerialOutputStream : public cli2::OutputStream
{
public:
    explicit SerialOutputStream(SerialImpl& serial) noexcept
        : serial_(serial) {}

    void putChar(char c) override
    {
        serial_.write(reinterpret_cast<const unsigned char*>(&c), 1);
    }

private:
    SerialImpl& serial_;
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
    cli2::internal::TerminalImpl terminal(out);
    terminal.setFilesystem(fs);
    terminal.setPrompt("cli2$ ");

    // ----- programs -----------------------------------------------------
    cli2::programs::registerAll(terminal);

    // ----- start (prints first prompt) ----------------------------------
    terminal.start();

    // ----- main loop ----------------------------------------------------
    while (true)
    {
        auto bytes = serial.read();
        for (unsigned char byte : bytes)
            terminal.processChar(static_cast<char>(byte));
    }

    return 0;
}

