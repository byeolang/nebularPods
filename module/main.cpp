#include "nebularpods/podManifest.hpp"
#include <tool.hpp>
#include <clog/enablesZone.hpp>
#include <iostream>

using namespace by;

namespace {
    toolResult run(const toolRequest& request) {
        if(request.command == "--version") return toolResult::success("neb " NEB_VERSION);
        if(request.command == "list") {
            auto dir =
                toolContext::findProject(std::filesystem::current_path(), std::filesystem::u8path(request.project));
            if(dir.empty()) return toolResult::failure("NO_PROJECT", "cannot find manifest.stela");
            auto project = podManifest::read(dir);
            if(!project) return toolResult::failure("INVALID_MANIFEST", "invalid project manifest");
            auto summary = project->name + " " + project->version;
            for(const auto& item: project->imports)
                summary += "\n  " + item.first + " " + item.second;
            return toolResult::success(summary);
        }
        return toolResult::success(
            "NebularPods — package manager for Byeol\n"
            "Usage: neb [list | --help | --version] [--format text|stela]\n"
            "  list         List declared imports\n"
            "  --help       Show available commands\n"
            "  --version    Show the installed neb version");
    }
}

int main(int argc, char** argv) {
    enablesZone quiet(false);
    toolStacker cli({
        {"list", 0, "show the project"}
    });
    auto request = cli.parse(flagArgs(argv + 1, argv + argc));
    auto result = request ? run(*request) : toolResult::invalidArgument(cli.getError());
    if(cli.getFormat() == "stela") return stelaReporter::write(result, std::cout);
    return textReporter::write(result, std::cout, std::cerr);
}
