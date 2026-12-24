#include "projectFlag.hpp"
#include "../podErrCode.hpp"

namespace by {

    BY(DEF_ME(projectFlag))

    namespace fs = std::filesystem;

    const nchar* me::getName() const { return "--project <folder>"; }

    const nchar* me::getDescription() const { return "the project to work on, not the nearest one."; }

    const strings& me::_getRegExpr() const {
        static strings inner{"^--project$"};
        return inner;
    }

    ncnt me::getArgCount() const { return 1; }

    fs::path me::find() const {
        // u8path: the command line is utf-8, a narrow path isn't on windows.
        std::error_code ec;
        fs::path dir = fs::canonical(fs::current_path() / fs::u8path(_dir), ec);
        WHEN(ec || !fs::is_directory(dir, ec)) .ret(fs::path());

        while(true) {
            const fs::file_status manifest = fs::status(dir / "manifest.stela", ec);
            WHEN(fs::is_regular_file(manifest)) .ret(dir);
            // a broken project or a mistyped --project must not select a parent project.
            WHEN(manifest.type() != fs::file_type::not_found) .ret(fs::path());
            WHEN(!_dir.empty() || dir == dir.root_path()) .ret(fs::path());
            dir = dir.parent_path();
        }
    }

    me::res me::_onTake(const flagArgs& tray, stacker& s) {
        _dir = tray[1];
        // empty stands for the nearest project, which isn't what an empty name asks for.
        if(_dir.empty()) s.getErrs().add(cmdErrCode::EMPTY_PROJECT);
        return MATCH;
    }
} // namespace by
