/** @file */
#pragma once

#include <flagStacker.hpp>

#include <filesystem>

namespace by {

    /** @brief `--project`: the project to work on instead of the nearest one */
    class projectFlag: public flag {
        BY(ME(projectFlag, flag))

    public:
        const nchar* getName() const override;
        const nchar* getDescription() const override;
        ncnt getArgCount() const override;

        /**
         * @return the folder `--project` names, or the nearest one above the working directory that
         *         holds a manifest.stela. empty when there is none.
         */
        std::filesystem::path find() const;

    protected:
        const strings& _getRegExpr() const override;
        res _onTake(const flagArgs& tray, stacker& s) override;

    private:
        std::string _dir;
    };
}
