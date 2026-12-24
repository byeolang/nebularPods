#include "podManifest.hpp"

#include <stela/ast.hpp>
#include <stela/parser/stelaParser.hpp>
#include <regex>

namespace by {
    BY_DEF_ME(podManifest)

    namespace fs = std::filesystem;

    namespace {
        std::string versionOf(stela& value) {
            auto* ver = dynamic_cast<verStela*>(&value);
            WHEN(!ver || ver->asRev() != 0) .ret(std::string());
            using std::to_string;
            return to_string(ver->asMajor()) + "." + to_string(ver->asMinor()) + "." + to_string(ver->asPatch());
        }

        nbool validName(const std::string& name) {
            static const std::regex pattern("[a-zA-Z_][a-zA-Z0-9_]*");
            return std::regex_match(name, pattern);
        }
    }

    std::optional<me> me::read(const fs::path& dir) {
        auto root = stelaParser().parseFromFile((dir / "manifest.stela").string());
        WHEN(!root) .ret(std::nullopt);
        const auto* name = dynamic_cast<strStela*>(&root->sub("name"));
        WHEN(!name || !validName(name->asStr())) .ret(std::nullopt);
        me manifest;
        manifest.name = name->asStr();
        manifest.version = versionOf(root->sub("ver"));
        WHEN(manifest.version.empty()) .ret(std::nullopt);

        auto& entries = root->sub("entrypoints");
        if(entries.isExist() && entries.len() == 1) {
            auto* entry = dynamic_cast<strStela*>(&entries.sub("byeol").sub("path"));
            if(entry) manifest.entry = fs::u8path(entry->asStr());
        }

        auto& path = root->sub("podDir");
        if(path.isExist()) {
            WHEN(!dynamic_cast<strStela*>(&path)) .ret(std::nullopt);
            manifest.podDir = fs::u8path(path.asStr()).lexically_normal();
            WHEN(manifest.podDir.empty() || manifest.podDir == "." || manifest.podDir.has_root_path() ||
                *manifest.podDir.begin() == "..")
                .ret(std::nullopt);
        }
        auto& imports = root->sub("imports");
        if(imports.isExist()) {
            WHEN(!dynamic_cast<defStela*>(&imports)) .ret(std::nullopt);
            for(auto it = imports.begin(); it != imports.end(); ++it) {
                auto& item = **it;
                if(dynamic_cast<emptyStela*>(&item)) continue;
                const auto version = versionOf(item);
                WHEN(!validName(item.getName()) || version.empty() ||
                    !manifest.imports.emplace(item.getName(), version).second)
                    .ret(std::nullopt);
            }
        }
        return manifest;
    }
} // namespace by
