/** @file */
#pragma once

#include <flagStacker.hpp>

namespace by {

    /** @brief `install`: puts a local pod into the project */
    class installFlag: public command {
        BY(ME(installFlag, command))

    public:
        installFlag(const projectFlag& project, const dryRunFlag& dryRun);

    public:
        const nchar* getName() const override;
        const nchar* getDescription() const override;
        nbool canPreview() const override;
        cmdResult run(const flagArgs& tray, stacker& s) override;

        void setSource(const std::filesystem::path& dir);

    protected:
        const strings& _getRegExpr() const override;

    private:
        const projectFlag& _project;
        const dryRunFlag& _dryRun;
        std::filesystem::path _source;
    };
}
