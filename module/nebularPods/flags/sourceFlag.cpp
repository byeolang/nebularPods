#include "sourceFlag.hpp"
#include "installFlag.hpp"

namespace by {

    BY(DEF_ME(sourceFlag))

    me::sourceFlag(installFlag& cmd): _install(cmd) {}

    const nchar* me::getName() const { return "--source <folder>"; }

    const nchar* me::getDescription() const { return "the local pod to install."; }

    const strings& me::_getRegExpr() const {
        static strings inner{"^--source$"};
        return inner;
    }

    ncnt me::getArgCount() const { return 1; }

    nbool me::isFor(const command& cmd) const { return &cmd == &_install; }

    me::res me::_onTake(const flagArgs& tray, stacker&) {
        _install.setSource(std::filesystem::u8path(tray[1]));
        return MATCH;
    }
}
