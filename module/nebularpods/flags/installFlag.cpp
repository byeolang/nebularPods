#include "installFlag.hpp"
#include "../installer.hpp"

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

    me::installFlag(const projectFlag& project, const dryRunFlag& dryRun): _project(project), _dryRun(dryRun) {}

    const nchar* me::getName() const { return "install"; }

    const nchar* me::getDescription() const { return "installs the pod in --source."; }

    const strings& me::_getRegExpr() const {
        static strings inner{"^install$"};
        return inner;
    }

    nbool me::canPreview() const { return true; }

    void me::setSource(const std::filesystem::path& dir) { _source = dir; }

    cmdResult me::run(const flagArgs&, stacker&) {
        const auto dir = _project.find();
        WHEN(dir.empty()) .ret(cmdResult::failure("NO_PROJECT", "cannot find manifest.stela"));
        const auto project = podManifest::read(dir);
        WHEN(!project) .ret(cmdResult::failure("INVALID_MANIFEST", "invalid project manifest"));
        WHEN(_source.empty()) .ret(cmdResult::invalidArgument("provide --source <folder>"));

        installPlan plan;
        cmdResult res = installer::plan(*project, dir, _source, plan);
        WHEN(res.getStatus() != cmdResult::OK) .ret(res);
        if(!_dryRun.isOn()) res = installer::apply(plan);
        WHEN(res.getStatus() != cmdResult::OK) .ret(res);
        return res.addDetail(new boolStela(plan.changed, "changed")).addDetail(_makePodStela(plan.pod));
    }
} // namespace by
