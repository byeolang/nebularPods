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
            if(!ver || ver->asRev() != 0) return {};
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
        if(!root) return std::nullopt;
        const auto* name = dynamic_cast<strStela*>(&root->sub("name"));
        if(!name || !validName(name->asStr())) return std::nullopt;
        me manifest;
        manifest.name = name->asStr();
        manifest.version = versionOf(root->sub("ver"));
        if(manifest.version.empty()) return std::nullopt;

        auto& entries = root->sub("entrypoints");
        if(entries.isExist() && entries.len() == 1) {
            auto* entry = dynamic_cast<strStela*>(&entries.sub("byeol").sub("path"));
            if(entry) manifest.entry = fs::u8path(entry->asStr());
        }

        auto& path = root->sub("podDir");
        if(path.isExist()) {
            if(!dynamic_cast<strStela*>(&path)) return std::nullopt;
            manifest.podDir = fs::u8path(path.asStr()).lexically_normal();
            if(manifest.podDir.empty() || manifest.podDir == "." || manifest.podDir.has_root_path() ||
                *manifest.podDir.begin() == "..")
                return std::nullopt;
        }
        auto& imports = root->sub("imports");
        if(imports.isExist()) {
            if(!dynamic_cast<defStela*>(&imports)) return std::nullopt;
            for(auto it = imports.begin(); it != imports.end(); ++it) {
                auto& item = **it;
                if(dynamic_cast<emptyStela*>(&item)) continue;
                const auto version = versionOf(item);
                if(!validName(item.getName()) || version.empty() ||
                    !manifest.imports.emplace(item.getName(), version).second)
                    return std::nullopt;
            }
        }
        return manifest;
    }
} // namespace by
