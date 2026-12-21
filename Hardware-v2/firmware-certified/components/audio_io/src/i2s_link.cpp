// uses-cert: stamp-file GOLD F6D1-73C1-167E-B76C
/// @file
/// The I2S link state machine.
#include "aio/i2s_link.hpp"

namespace aio {

// uses-cert: stamp GOLD 0041-EF39-0AF5-DA68
I2sStatus I2sLink::start()
{
    if (!conditions_.optionEnabled()) {
        return disable();
    }
    if (!conditions_.dspRunning()) {
        return std::unexpected(I2sError::NotReady);
    }
    if (state_ == I2sLinkState::Open) {
        return {};
    }
    return openChannel();
}

// uses-cert: stamp GOLD 5315-417A-17CB-E471
I2sStatus I2sLink::openChannel()
{
    const auto opened = api_.open(config_);
    if (opened) {
        state_ = I2sLinkState::Open;
    }
    return opened;
}

// uses-cert: stamp GOLD E355-398E-A8FB-CD16
I2sStatus I2sLink::disable()
{
    closeIfOpen();
    const auto parked = parkPins();
    state_ = I2sLinkState::Disabled;
    if (!parked) {
        return parked;
    }
    return std::unexpected(I2sError::Disabled);
}

// uses-cert: stamp GOLD C814-3D3A-842D-E299
void I2sLink::closeIfOpen()
{
    if (state_ == I2sLinkState::Open) {
        api_.close();
    }
}

// uses-cert: stamp GOLD DA12-A12A-3C7F-575B
I2sStatus I2sLink::parkPins()
{
    I2sStatus outcome{};
    for (auto* pin : {&pins_.bclk, &pins_.ws, &pins_.dout, &pins_.din}) {
        if (!pin->releaseToHighZ()) {
            outcome = std::unexpected(I2sError::IoFailed);
        }
    }
    return outcome;
}

}  // namespace aio
