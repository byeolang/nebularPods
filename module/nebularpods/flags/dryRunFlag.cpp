#include "dryRunFlag.hpp"
#include "installFlag.hpp"

namespace by {

    BY(DEF_ME(dryRunFlag))

    me::dryRunFlag(installFlag& cmd): _install(cmd) {}

    const nchar* me::getName() const { return "--dry-run"; }

    const nchar* me::getDescription() const { return "shows the changes without making them."; }

    const strings& me::_getRegExpr() const {
        static strings inner{"^--dry-run$"};
        return inner;
    }

    nbool me::isFor(const command& cmd) const { return &cmd == &_install; }

    me::res me::_onTake(const flagArgs&, stacker&) {
        _install.setDryRun(true);
        return MATCH;
    }
}
