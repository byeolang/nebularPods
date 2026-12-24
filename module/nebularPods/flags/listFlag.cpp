#include "listFlag.hpp"
#include "projectFlag.hpp"
#include "../podManifest.hpp"
#include "../podErrCode.hpp"

namespace by {

    BY(DEF_ME(listFlag))

    me::listFlag(const projectFlag& project): _project(project) {}

    const nchar* me::getName() const { return "list"; }

    const nchar* me::getDescription() const { return "the project and its declared imports."; }

    const strings& me::_getRegExpr() const {
        static strings inner{"^list$"};
        return inner;
    }

    cmdRes me::run(const flagArgs&, stacker&) {
        const auto dir = _project.find();
        WHEN(dir.empty()) .ret(cmdRes::failure(cmdErrCode::NO_PROJECT));
        const auto project = podManifest::read(dir);
        WHEN(!project) .ret(cmdRes::failure(cmdErrCode::INVALID_MANIFEST));

        std::string summary = project->name + " " + project->version;
        for(const auto& item: project->imports)
            summary += "\n  " + item.first + " " + item.second;
        return cmdRes::success(summary);
    }
}
