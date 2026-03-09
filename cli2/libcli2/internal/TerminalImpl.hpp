#pragma once

/**
 * @file TerminalImpl.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/Terminal.hpp>

namespace cli2::internal
{
    class TerminalImpl: public Terminal
    {
        void processChar(char c) override;

        void setPrompt(etl::string_view) override;

    private:
        etl::string_view prompt = "cli2$";
    };
}