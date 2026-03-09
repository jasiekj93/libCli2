#pragma once

/**
 * @file Arguments.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <etl/vector.h>
#include <etl/string.h> 

#include <libcli2/Configuration.hpp>

namespace cli2
{
    using Arguments = etl::vector<etl::string<Configuration::MAX_ARGUMENT_LENGTH>, Configuration::MAX_ARGUMENTS>;
}