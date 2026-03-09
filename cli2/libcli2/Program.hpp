#pragma once

/**
 * @file Program.hpp
 * @author Adrian Szczepanski
 * @date 09-03-2026
 */

#include <libcli2/InputStream.hpp>
#include <libcli2/OutputStream.hpp>
#include <libcli2/Arguments.hpp>

namespace cli2
{
    class Program
    {
    public:
        Program(etl::string_view name) : name(name) {}
        virtual ~Program() = default;

        virtual void run(InputStream&, OutputStream&, const Arguments&) = 0;

        inline auto getName() const { return name; }

    protected:
        etl::string_view name;
    };