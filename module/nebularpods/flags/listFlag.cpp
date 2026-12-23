#include "listFlag.hpp"
#include "projectFlag.hpp"
#include "../podManifest.hpp"

namespace by {

    BY(DEF_ME(listFlag))

    me::listFlag(const projectFlag& project): _project(project) {}

    const nchar* me::getName() const { return "list"; }

    const nchar* me::getDescription() const { return "the project and its declared imports."; }

    const strings& me::_getRegExpr() const {
        static strings inner{"^list$"};
        return inner;
    }

    cmdResult me::run(const flagArgs&, stacker&) {
        const auto dir = _project.find();
        WHEN(dir.empty()) .ret(cmdResult::failure("NO_PROJECT", "cannot find manifest.stela"));
        const auto project = podManifest::read(dir);
        WHEN(!project) .ret(cmdResult::failure("INVALID_MANIFEST", "invalid project manifest"));

        std::string summary = project->name + " " + project->version;
        for(const auto& item: project->imports)
            summary += "\n  " + item.first + " " + item.second;
        return cmdResult::success(summary);
    }
}
