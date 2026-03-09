#pragma once

/**
 * @file Terminal.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <etl/string.h>

#include <libcli2/Configuration.hpp>
#include <libcli2/Program.hpp>

namespace cli2
{
    class Terminal
    {
    public:
        virtual ~Terminal() = default;

        virtual void processChar(char c) = 0;

        virtual void setPrompt(etl::string_view) = 0;
    };

} // namespace cli2
