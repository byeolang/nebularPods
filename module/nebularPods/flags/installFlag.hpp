/** @file */
#pragma once

#include <flagStacker.hpp>

#include <filesystem>

namespace by {

    class projectFlag;

    /** @brief `install`: puts a local pod into the project */
    class installFlag: public command {
        BY(ME(installFlag, command))

    public:
        installFlag(const projectFlag& project);

    public:
        const nchar* getName() const override;
        const nchar* getDescription() const override;
        cmdResult run(const flagArgs& tray, stacker& s) override;

        void setDryRun(nbool on);
        void setSource(const std::filesystem::path& dir);

    protected:
        const strings& _getRegExpr() const override;

    private:
        const projectFlag& _project;
        nbool _isDryRun = false;
        std::filesystem::path _source;
    };
}
