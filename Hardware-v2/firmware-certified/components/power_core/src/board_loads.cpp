// uses-cert: stamp-file GOLD 27FC-90D9-B298-26B8
/// @file
/// Asks the views.

#include "power/board_loads.hpp"

namespace power {

// uses-cert: stamp GOLD F531-5146-7774-C91E
Loads BoardLoads::loads() const
{
    return {views_.analog.analogOn() ? AnalogState::On : AnalogState::Off,
            views_.listening.view(views_.clock.now()).state};
}

}  // namespace power
