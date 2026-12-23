/// @file
#pragma once

#include "podManifest.hpp"
#include <flagStacker/output/cmdResult.hpp>

namespace by {
    /// @brief Preview of the only direct import supported by the local installer.
    struct installPlan {
        std::filesystem::path source;
        std::filesystem::path target;
        podManifest pod;
        nbool changed = false;
    };

    /// @brief Validates a local source against the project's direct imports.
    class installer {
        BY(ME(installer))

    public:
        static cmdResult apply(const installPlan& plan);
        static cmdResult plan(const podManifest& project, const std::filesystem::path& dir,
            const std::filesystem::path& source, installPlan& out);
    };
}
