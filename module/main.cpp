#include <tool.hpp>
#include <iostream>

using namespace by;

int main(int argc, char** argv) {
    toolStacker cli({});
    auto request = cli.parse(flagArgs(argv + 1, argv + argc));
    if(!request || request->command != "--version")
        return textReporter::write(toolResult::invalidArgument("usage: neb --version"), std::cout, std::cerr);
    return textReporter::write(toolResult::success("neb " NEB_VERSION), std::cout, std::cerr);
}
