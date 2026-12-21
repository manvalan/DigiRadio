// uses-cert: stamp-file GOLD 7FAF-20B8-94F0-4B3C
/// @file
/// The I2S link state machine.
#include "aio/i2s_link.hpp"

namespace aio {

// uses-cert: stamp GOLD 6ACB-363C-7B67-FF00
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

// uses-cert: stamp GOLD E79D-91CB-EF5E-945F
I2sStatus I2sLink::openChannel()
{
    if (api_.open(config_)) {
        state_ = I2sLinkState::Open;
        return {};
    }
    const auto parked = parkPins();
    if (!parked) {
        return parked;
    }
    return std::unexpected(I2sError::OpenFailed);
}

// uses-cert: stamp GOLD 9F6B-4B86-429B-5F41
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

// uses-cert: stamp GOLD 3E97-A95C-7ABA-484B
void I2sLink::closeIfOpen()
{
    if (state_ == I2sLinkState::Open) {
        api_.close();
    }
}

// uses-cert: stamp GOLD 61E2-1AF5-B5EF-086A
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

// uses-cert: stamp GOLD FC8E-6E3D-84B8-90AB
I2sStatus I2sLink::stop()
{
    closeIfOpen();
    state_ = I2sLinkState::Parked;
    return parkPins();
}

}  // namespace aio
