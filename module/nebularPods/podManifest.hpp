/// @file
#pragma once

#include <filesystem>
#include <map>
#include <optional>
#include <string>

namespace by {
    /// @brief Metadata read from a project or local pod without running its code.
    struct podManifest {
        std::string name;
        std::string version;
        std::filesystem::path entry;
        std::map<std::string, std::string> imports;
        std::filesystem::path podDir = ".pods";

        static std::optional<podManifest> read(const std::filesystem::path& dir);
    };
}
