/** @file */
#pragma once

#include <flagStacker.hpp>

namespace by {

    class installFlag;

    /** @brief `--source`: the folder @ref installFlag takes the pod from */
    class sourceFlag: public flag {
        BY(ME(sourceFlag, flag))

    public:
        sourceFlag(installFlag& cmd);

    public:
        const nchar* getName() const override;
        const nchar* getDescription() const override;
        ncnt getArgCount() const override;
        nbool isFor(const command& cmd) const override;

    protected:
        const strings& _getRegExpr() const override;
        res _onTake(const flagArgs& tray, stacker& s) override;

    private:
        installFlag& _install;
    };
}
