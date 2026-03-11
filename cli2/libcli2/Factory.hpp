#pragma once

/**
 * @file Factory.hpp
 * @author Adrian Szczepanski
 * @date 11-03-2026
 */

#include <memory>

#include <libcli2/Terminal.hpp>

namespace cli2
{
    class Factory
    {
    public:
        static std::shared_ptr<Terminal> createTerminal(OutputStream& out);
        static std::shared_ptr<Terminal> createTerminal(OutputStream& out, OutputStream& err);
    };
} // namespace cli2