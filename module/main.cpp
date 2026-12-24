#include "nebularPods/podStacker.hpp"
#include <clog/enablesZone.hpp>

using namespace by;

int main(int argc, char** argv) {
    enablesZone quiet(false);
    return podStacker().run(flagArgs(argv + 1, argv + argc));
}
