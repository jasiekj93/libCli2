#pragma once

/**
 * @file programs/Man.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 *
 * Built-in @c man program — displays the manual (name, synopsis, options)
 * for registered programs.
 *
 * @note The program needs a reference to the terminal's program list.
 *       Call setTerminal() before registering, or use registerAll() from
 *       AllPrograms.hpp which handles this automatically.
 */

#include <libcli2/Program.hpp>

namespace cli2
{
    class Terminal; 

    namespace programs
    {
        class Man : public Program
        {
        public:
            explicit Man(Terminal* terminal) : Program("man", "Display manual page for a program"), terminal(terminal) {}

            int run(const Arguments& args, ProgramContext& ctx) override;
            etl::string_view getSynopsis() const  override;

        private:
            const Terminal* terminal = nullptr;
        };
    }
} // namespace cli2