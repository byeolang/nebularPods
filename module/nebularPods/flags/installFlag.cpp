#include "installFlag.hpp"
#include "projectFlag.hpp"
#include "../installer.hpp"
#include "../podErrCode.hpp"

namespace by {

    BY(DEF_ME(installFlag))

    namespace {
        defStela* _makePodStela(const podManifest& pod) {
            // the string constructor pads the revision, but imports use three components.
            const verStela parsed(pod.version);
            auto* ver = new verStela(parsed.asMajor(), parsed.asMinor(), parsed.asPatch());
            ver->setName("ver");

            auto* ret = new defStela("pod");
            ret->put(new strStela(pod.name, "name"));
            ret->put(ver);
            return ret;
        }
    }

    me::installFlag(const projectFlag& project): _project(project) {}

    const nchar* me::getName() const { return "install"; }

    const nchar* me::getDescription() const { return "installs the pod in --source."; }

    const strings& me::_getRegExpr() const {
        static strings inner{"^install$"};
        return inner;
    }

    void me::setDryRun(nbool on) { _isDryRun = on; }

    void me::setSource(const std::filesystem::path& dir) { _source = dir; }

    cmdRes me::run(const flagArgs&, stacker&) {
        const auto dir = _project.find();
        WHEN(dir.empty()) .ret(cmdRes::failure(cmdErrCode::NO_PROJECT));
        const auto project = podManifest::read(dir);
        WHEN(!project) .ret(cmdRes::failure(cmdErrCode::INVALID_MANIFEST));
        WHEN(_source.empty()) .ret(cmdRes::invalidArgument(cmdErrCode::MISSING_SOURCE));

        installPlan plan;
        cmdRes res = installer::plan(*project, dir, _source, plan);
        WHEN(res.getStatus() != cmdRes::OK) .ret(res);
        if(!_isDryRun) res = installer::apply(plan);
        WHEN(res.getStatus() != cmdRes::OK) .ret(res);
        return res.addDetail(new boolStela(plan.changed, "changed")).addDetail(_makePodStela(plan.pod));
    }
} // namespace by
