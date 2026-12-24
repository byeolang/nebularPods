/** @file */
#pragma once

#include <flagStacker.hpp>

namespace by {

    /**
     * @brief the `neb` command: every command and option it takes
     */
    class podStacker: public stacker {
        BY(ME(podStacker, stacker))

    public:
        podStacker();

    protected:
        void _initFlags(flags& tray) const override;
    };
}
