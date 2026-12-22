#include "installer.hpp"

namespace by {
    BY_DEF_ME(installer)

    namespace fs = std::filesystem;

    namespace {
        nbool isSourceDir(const fs::path& source, const fs::path& entry) {
            if(entry.empty() || entry.has_root_path()) return false;
            for(const auto& part: entry)
                if(part == "..") return false;
            const auto dir = source / entry;
            if(!fs::is_directory(dir)) return false;
            nbool found = false;
            for(const auto& file: fs::recursive_directory_iterator(dir)) {
                if(file.is_symlink()) return false;
                if(file.is_directory()) continue;
                if(!file.is_regular_file() || file.path().extension() != ".byeol") return false;
                found = true;
            }
            return found;
        }

        nbool hasLink(const fs::path& base, const fs::path& rel) {
            auto current = base;
            for(const auto& part: rel) {
                current /= part;
                if(fs::is_symlink(current)) return true;
            }
            return false;
        }
    } // namespace

    toolResult me::apply(const installPlan& plan) {
        if(!plan.changed) return toolResult::success("already installed " + plan.pod.name + " " + plan.pod.version);
        const auto base = plan.target.parent_path();
        fs::create_directories(base);
        const auto stage = base / (".tmp-" + plan.pod.name);
        if(!fs::create_directory(stage)) return toolResult::failure("INSTALL_BUSY", "staging directory already exists");

        struct cleanup {
            fs::path dir;

            ~cleanup() {
                if(dir.empty()) return;
                std::error_code ignored;
                fs::remove_all(dir, ignored);
            }
        } guard{stage};

        const auto& entry = plan.pod.entry;
        fs::create_directories((stage / entry).parent_path());
        fs::copy(plan.source / entry, stage / entry, fs::copy_options::recursive | fs::copy_options::skip_symlinks);
        fs::copy_file(plan.source / "manifest.stela", stage / "manifest.stela");
        if(fs::exists(plan.target)) return toolResult::failure("INSTALL_CONFLICT", "target appeared during install");
        fs::rename(stage, plan.target);
        guard.dir.clear();
        return toolResult::success("installed " + plan.pod.name + " " + plan.pod.version);
    }

    toolResult me::plan(const podManifest& project, const fs::path& dir, const fs::path& source, installPlan& out) {
        if(!fs::is_regular_file(fs::symlink_status(source / "manifest.stela")))
            return toolResult::failure("INVALID_SOURCE", "expected a local manifest");
        auto pod = podManifest::read(source);
        if(!pod || pod->entry.empty()) return toolResult::failure("INVALID_SOURCE", "expected a Byeol source pod");
        if(!pod->imports.empty()) return toolResult::failure("INDIRECT_IMPORT", "cannot install indirect imports yet");
        if(project.imports.size() != 1)
            return toolResult::failure("IMPORT_COUNT", "local install requires one direct import");
        const auto& wanted = *project.imports.begin();
        if(wanted.first != pod->name)
            return toolResult::failure("NAME_MISMATCH", "expected " + wanted.first + ", found " + pod->name);
        if(wanted.second != pod->version)
            return toolResult::failure("VERSION_MISMATCH", "expected " + wanted.second + ", found " + pod->version);
        const auto entry = pod->entry;
        if(entry.has_root_path() || hasLink(source, entry) || !isSourceDir(source, entry))
            return toolResult::failure("INVALID_SOURCE", "expected a folder of .byeol files within the pod");

        const auto target = dir / project.podDir / pod->name;
        if(hasLink(dir, project.podDir / pod->name))
            return toolResult::failure("INVALID_TARGET", "refusing a symlink in the installation path");
        const auto location = fs::weakly_canonical(target).lexically_relative(fs::canonical(source));
        if(!location.empty() && *location.begin() != "..")
            return toolResult::failure("INVALID_TARGET", "cannot install inside the source pod");

        const nbool changed = !fs::exists(target);
        if(!changed) {
            auto installed = podManifest::read(target);
            if(!installed || installed->name != pod->name || installed->version != pod->version ||
                installed->entry != entry || hasLink(target, entry) || !isSourceDir(target, entry))
                return toolResult::failure("INSTALL_CONFLICT", "installation directory already occupied");
        }
        out = {source, target, *pod, changed};
        if(!changed) return toolResult::success("already installed " + pod->name + " " + pod->version);
        return toolResult::success("would install " + pod->name + " " + pod->version);
    }
} // namespace by
