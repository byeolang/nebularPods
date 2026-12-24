/** @file */
#pragma once

#include <flagStacker.hpp>

namespace by {

    class installFlag;

    /** @brief `--dry-run`: shows what @ref installFlag would change, without changing it */
    class dryRunFlag: public flag {
        BY(ME(dryRunFlag, flag))

    public:
        dryRunFlag(installFlag& cmd);

    public:
        const nchar* getName() const override;
        const nchar* getDescription() const override;
        nbool isFor(const command& cmd) const override;

    protected:
        const strings& _getRegExpr() const override;
        res _onTake(const flagArgs& tray, stacker& s) override;

    private:
        installFlag& _install;
    };
}
