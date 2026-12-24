#include "installer.hpp"
#include "podErrCode.hpp"

namespace by {
    BY_DEF_ME(installer)

    namespace fs = std::filesystem;

    namespace {
        nbool isSourceDir(const fs::path& source, const fs::path& entry) {
            WHEN(entry.empty() || entry.has_root_path()) .ret(false);
            for(const auto& part: entry)
                WHEN(part == "..") .ret(false);
            const auto dir = source / entry;
            WHEN(!fs::is_directory(dir)) .ret(false);
            nbool found = false;
            for(const auto& file: fs::recursive_directory_iterator(dir)) {
                WHEN(file.is_symlink()) .ret(false);
                if(file.is_directory()) continue;
                WHEN(!file.is_regular_file() || file.path().extension() != ".byeol") .ret(false);
                found = true;
            }
            return found;
        }

        nbool hasLink(const fs::path& base, const fs::path& rel) {
            auto current = base;
            for(const auto& part: rel) {
                current /= part;
                WHEN(fs::is_symlink(current)) .ret(true);
            }
            return false;
        }

        nbool matches(const fs::path& folder, const podManifest& expected) {
            WHEN(!fs::is_regular_file(fs::symlink_status(folder / "manifest.stela"))) .ret(false);
            auto copy = podManifest::read(folder);
            return copy && copy->name == expected.name && copy->version == expected.version &&
                copy->entry == expected.entry && copy->imports.empty() && !hasLink(folder, copy->entry) &&
                isSourceDir(folder, copy->entry);
        }
    } // namespace

    cmdRes me::apply(const installPlan& plan) {
        WHEN(!plan.changed) .ret(cmdRes::success("already installed " + plan.pod.name + " " + plan.pod.version));
        const auto base = plan.target.parent_path();
        fs::create_directories(base);
        const auto stage = base / (".tmp-" + plan.pod.name);
        WHEN(!fs::create_directory(stage)) .ret(cmdRes::failure(cmdErrCode::INSTALL_BUSY));

        struct cleanup {
            fs::path dir;

            ~cleanup() {
                std::error_code ignored;
                if(!dir.empty()) fs::remove_all(dir, ignored);
            }
        } guard{stage};

        const auto& entry = plan.pod.entry;
        fs::create_directories((stage / entry).parent_path());
        fs::copy(plan.source / entry, stage / entry, fs::copy_options::recursive | fs::copy_options::skip_symlinks);
        fs::copy_file(plan.source / "manifest.stela", stage / "manifest.stela");
        WHEN(!matches(stage, plan.pod)) .ret(cmdRes::failure(cmdErrCode::SOURCE_CHANGED));
        WHEN(fs::exists(fs::symlink_status(plan.target))) .ret(cmdRes::failure(cmdErrCode::TARGET_APPEARED));
        fs::rename(stage, plan.target);
        guard.dir.clear();
        return cmdRes::success("installed " + plan.pod.name + " " + plan.pod.version);
    }

    cmdRes me::plan(const podManifest& project, const fs::path& dir, const fs::path& source, installPlan& out) {
        WHEN(!fs::is_regular_file(fs::symlink_status(source / "manifest.stela")))
            .ret(cmdRes::failure(cmdErrCode::NO_SOURCE_MANIFEST));
        auto pod = podManifest::read(source);
        WHEN(!pod || pod->entry.empty()) .ret(cmdRes::failure(cmdErrCode::INVALID_SOURCE_POD));
        WHEN(!pod->imports.empty()) .ret(cmdRes::failure(cmdErrCode::INDIRECT_IMPORT));
        WHEN(project.imports.size() != 1) .ret(cmdRes::failure(cmdErrCode::IMPORT_COUNT));
        const auto& wanted = *project.imports.begin();
        WHEN(wanted.first != pod->name) .ret(cmdRes::failure(cmdErrCode::NAME_MISMATCH.with(wanted.first, pod->name)));
        WHEN(wanted.second != pod->version)
            .ret(cmdRes::failure(cmdErrCode::VERSION_MISMATCH.with(wanted.second, pod->version)));
        const auto entry = pod->entry;
        WHEN(entry.has_root_path() || hasLink(source, entry) || !isSourceDir(source, entry))
            .ret(cmdRes::failure(cmdErrCode::INVALID_ENTRY));

        const auto target = dir / project.podDir / pod->name;
        WHEN(hasLink(dir, project.podDir / pod->name)) .ret(cmdRes::failure(cmdErrCode::TARGET_IS_LINK));
        const auto location = fs::weakly_canonical(target).lexically_relative(fs::canonical(source));
        WHEN(!location.empty() && *location.begin() != "..") .ret(cmdRes::failure(cmdErrCode::TARGET_IN_SOURCE));

        const nbool changed = !fs::exists(target);
        WHEN(!changed && !matches(target, *pod)) .ret(cmdRes::failure(cmdErrCode::TARGET_OCCUPIED));
        out = {source, target, *pod, changed};
        WHEN(!changed) .ret(cmdRes::success("already installed " + pod->name + " " + pod->version));
        return cmdRes::success("would install " + pod->name + " " + pod->version);
    }
} // namespace by
