/// @file
#pragma once

#include "podManifest.hpp"
#include <tool/output/toolResult.hpp>

namespace by {
    /// @brief Validates a local source against the project's direct imports.
    class installer {
        BY(ME(installer))

    public:
        static toolResult check(const podManifest& project, const std::filesystem::path& source);
    };
}
