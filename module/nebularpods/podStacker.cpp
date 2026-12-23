#include "podStacker.hpp"
#include "flags/installFlag.hpp"
#include "flags/listFlag.hpp"
#include "flags/sourceFlag.hpp"

namespace by {

    BY(DEF_ME(podStacker))

    me::podStacker(): super("neb", NEB_VERSION, "NebularPods - package manager for Byeol") {}

    void me::_initFlags(flags& tray) const {
        auto* project = new projectFlag();
        auto* dryRun = new dryRunFlag();
        auto* install = new installFlag(*project, *dryRun);
        tray.push_back(new listFlag(*project));
        tray.push_back(install);
        tray.push_back(new sourceFlag(*install));
        tray.push_back(project);
        tray.push_back(dryRun);
        super::_initFlags(tray);
    }
}
