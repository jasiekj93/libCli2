#pragma once

/**
 * @file programs/AllPrograms.hpp
 * @brief Convenience header — includes and registers all built-in programs.
 *
 * Usage:
 * @code
 *   #include <libcli2/programs/AllPrograms.hpp>
 *   #include <libcli2/internal/TerminalImpl.hpp>
 *
 *   cli2::internal::TerminalImpl terminal(uart_out);
 *   cli2::programs::registerAll(terminal);
 *   terminal.start();
 * @endcode
 */

#include <libcli2/programs/Echo.hpp>
#include <libcli2/programs/Pwd.hpp>
#include <libcli2/programs/Cat.hpp>
#include <libcli2/programs/Ls.hpp>
#include <libcli2/programs/Mkdir.hpp>
#include <libcli2/programs/Rm.hpp>
#include <libcli2/programs/Rmdir.hpp>
#include <libcli2/programs/Tree.hpp>
#include <libcli2/programs/Du.hpp>
#include <libcli2/programs/Man.hpp>
#include <libcli2/programs/Ed.hpp>
#include <libcli2/programs/Touch.hpp>
#include <libcli2/programs/Hexdump.hpp>
#include <libcli2/internal/TerminalImpl.hpp>

namespace cli2::programs
{
    // One static instance of every built-in program.
    // Using inline variables so the header can be included in multiple
    // translation units without ODR violations.
    inline Echo  g_echo;
    inline Pwd   g_pwd;
    inline Cat   g_cat;
    inline Ls    g_ls;
    inline Mkdir g_mkdir;
    inline Rm    g_rm;
    inline Rmdir g_rmdir;
    inline Tree  g_tree;
    inline Du    g_du;
    inline Man     g_man;
    inline Ed      g_ed;
    inline Touch   g_touch;
    inline Hexdump g_hexdump;

    /**
     * @brief Register all built-in programs with a TerminalImpl instance.
     * @param terminal  The terminal to register programs with.
     */
    inline void registerAll(internal::TerminalImpl& terminal) noexcept
    {
        terminal.addProgram(g_echo);
        terminal.addProgram(g_pwd);
        terminal.addProgram(g_cat);
        terminal.addProgram(g_ls);
        terminal.addProgram(g_mkdir);
        terminal.addProgram(g_rm);
        terminal.addProgram(g_rmdir);
        terminal.addProgram(g_tree);
        terminal.addProgram(g_du);
        g_man.setTerminal(terminal);
        terminal.addProgram(g_man);
        g_ed.setTerminal(terminal);
        terminal.addProgram(g_ed);
        terminal.addProgram(g_touch);
        terminal.addProgram(g_hexdump);
    }

} // namespace cli2::programs
