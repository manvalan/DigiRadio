// uses-cert: stamp-file GOLD B80A-F094-4965-DF5C
/// @file
/// The I2S link state machine.
#include "aio/i2s_link.hpp"

namespace aio {

// uses-cert: stamp GOLD 09A5-07C1-4965-6E07
I2sStatus I2sLink::start()
{
    return openChannel();
}

// uses-cert: stamp GOLD 8BDB-C734-674D-991A
I2sStatus I2sLink::openChannel()
{
    const auto opened = api_.open(config_);
    if (opened) {
        state_ = I2sLinkState::Open;
    }
    return opened;
}

}  // namespace aio
