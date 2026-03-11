#include "Factory.hpp"

#include <libcli2/internal/TerminalImpl.hpp>

using namespace cli2;

std::shared_ptr<Terminal> cli2::Factory::createTerminal(OutputStream& out)
{
    return std::make_shared<internal::TerminalImpl>(out);
}

std::shared_ptr<Terminal> cli2::Factory::createTerminal(OutputStream& out, OutputStream& err)
{
    return std::make_shared<internal::TerminalImpl>(out, err);
}