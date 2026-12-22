#include <tool.hpp>
#include <clog/enablesZone.hpp>
#include <iostream>

using namespace by;

namespace {
    toolResult run(const toolRequest& request) {
        if(request.command == "--version") return toolResult::success("neb " NEB_VERSION);
        return toolResult::success(
            "NebularPods — package manager for Byeol\n"
            "Usage: neb [--help | --version] [--format text|stela]\n"
            "  --help       Show available commands\n"
            "  --version    Show the installed neb version");
    }
}

int main(int argc, char** argv) {
    enablesZone quiet(false);
    toolStacker cli({});
    auto request = cli.parse(flagArgs(argv + 1, argv + argc));
    auto result = request ? run(*request) : toolResult::invalidArgument(cli.getError());
    if(cli.getFormat() == "stela") return stelaReporter::write(result, std::cout);
    return textReporter::write(result, std::cout, std::cerr);
}
