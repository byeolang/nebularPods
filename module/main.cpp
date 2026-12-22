#include "nebularpods/installer.hpp"
#include <tool.hpp>
#include <clog/enablesZone.hpp>
#include <iostream>
#include <stela/ast.hpp>

using namespace by;

namespace {
    toolResult run(const toolRequest& request, installPlan& plan) try {
        if(request.command == "--version") return toolResult::success("neb " NEB_VERSION);
        if(request.command == "list" || request.command == "install") {
            auto dir =
                toolContext::findProject(std::filesystem::current_path(), std::filesystem::u8path(request.project));
            if(dir.empty()) return toolResult::failure("NO_PROJECT", "cannot find manifest.stela");
            auto project = podManifest::read(dir);
            if(!project) return toolResult::failure("INVALID_MANIFEST", "invalid project manifest");
            if(request.command == "install") {
                auto source = request.options.find("--source");
                if(source == request.options.end()) return toolResult::invalidArgument("provide --source <folder>");
                auto result = installer::plan(*project, dir, std::filesystem::u8path(source->second), plan);
                if(request.dryRun || result.getStatus() != toolResult::OK) return result;
                return installer::apply(plan);
            }
            auto summary = project->name + " " + project->version;
            for(const auto& item: project->imports)
                summary += "\n  " + item.first + " " + item.second;
            return toolResult::success(summary);
        }
        return toolResult::success(
            "NebularPods — package manager for Byeol\n"
            "Usage: neb [list | install | --help | --version] [--format text|stela]\n"
            "  install --source <folder> [--dry-run]    Install a local pod\n"
            "  list         List declared imports\n"
            "  --help       Show available commands\n"
            "  --version    Show the installed neb version");
    } catch(const std::filesystem::filesystem_error& e) { return toolResult::failure("IO_ERROR", e.what()); }
} // namespace

int main(int argc, char** argv) {
    enablesZone quiet(false);
    toolStacker cli({
        {"list", 0, "show the project"},
        {"install", 0, "install a local pod", true, {"--source"}}
    });
    auto request = cli.parse(flagArgs(argv + 1, argv + argc));
    installPlan plan;
    auto result = request ? run(*request, plan) : toolResult::invalidArgument(cli.getError());
    if(cli.getFormat() == "stela") {
        return stelaReporter::write(result, std::cout, [&](defStela& root) {
            if(plan.target.empty() || result.getStatus() != toolResult::OK) return;
            root.add(new boolStela(plan.changed, "changed"));
            auto* pod = new defStela("pod");
            root.add(pod);
            pod->add(new strStela(plan.pod.name, "name"));
            // The string constructor pads the revision, but imports use three components.
            const verStela selected(plan.pod.version);
            auto* version = new verStela(selected.asMajor(), selected.asMinor(), selected.asPatch());
            version->setName("ver");
            pod->add(version);
        });
    }
    return textReporter::write(result, std::cout, std::cerr);
}
