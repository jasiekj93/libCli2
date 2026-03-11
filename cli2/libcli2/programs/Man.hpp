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
            Man() : Program("man", "Display manual page for a program") {}

            int run(const Arguments& args, ProgramContext& ctx) override;
            etl::string_view getSynopsis() const  override;

            /**
             * @brief Bind this program to a terminal so it can look up other programs.
             * @param terminal  The terminal whose program list is searched.
             */
            inline void setTerminal(const Terminal& terminal) 
            {
                this->terminal = &terminal;
            }

        private:
            const Terminal* terminal = nullptr;
        };
    }
} // namespace cli2