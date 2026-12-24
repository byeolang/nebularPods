/** @file */
#pragma once

#include <flagStacker.hpp>

namespace by {

    class projectFlag;

    /** @brief `list`: the project and its declared imports */
    class listFlag: public command {
        BY(ME(listFlag, command))

    public:
        listFlag(const projectFlag& project);

    public:
        const nchar* getName() const override;
        const nchar* getDescription() const override;
        cmdResult run(const flagArgs& tray, stacker& s) override;

    protected:
        const strings& _getRegExpr() const override;

    private:
        const projectFlag& _project;
    };
}
