#pragma once

/**
 * @file programs/Mount.hpp
 * @author Adrian Szczepanski
 * @date 11-03-2026
 *
 * Mount / unmount a filesystem.
 *
 * Usage:
 *   mount          — mount the filesystem
 *   mount -u       — unmount the filesystem
 */

#include <libcli2/Program.hpp>

namespace cli2::programs
{
    class Mount : public Program
    {
    public:
        Mount() : Program("mount", "Mount or unmount the filesystem") {}

        int run(const Arguments& args, ProgramContext& ctx) override;
        etl::string_view getSynopsis() const override;
        OptionList getOptions() const override;
    };

} // namespace cli2::programs
