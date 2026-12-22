#include "installer.hpp"

namespace by {
    BY_DEF_ME(installer)

    namespace fs = std::filesystem;

    toolResult me::check(const podManifest& project, const fs::path& source) {
        auto pod = podManifest::read(source);
        if(!pod || pod->entry.empty()) return toolResult::failure("INVALID_SOURCE", "expected a Byeol source pod");
        if(!pod->imports.empty()) return toolResult::failure("INDIRECT_IMPORT", "cannot install indirect imports yet");
        if(project.imports.size() != 1)
            return toolResult::failure("IMPORT_COUNT", "local install requires one direct import");
        const auto& wanted = *project.imports.begin();
        if(wanted.first != pod->name)
            return toolResult::failure("NAME_MISMATCH", "expected " + wanted.first + ", found " + pod->name);
        if(wanted.second != pod->version)
            return toolResult::failure("VERSION_MISMATCH", "expected " + wanted.second + ", found " + pod->version);
        return toolResult::success("verified " + pod->name + " " + pod->version);
    }
}
