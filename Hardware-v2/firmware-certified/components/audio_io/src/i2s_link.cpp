// uses-cert: stamp-file GOLD 83C4-0DD9-E3C4-6981
/// @file
/// The I2S link state machine.
#include "aio/i2s_link.hpp"

#include "aio/audio_constants.hpp"

namespace aio {

// uses-cert: stamp GOLD BF8A-B303-CF1A-0B80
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

// uses-cert: stamp GOLD 198C-CCB1-EF42-5812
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

// uses-cert: stamp GOLD 65A2-8F92-90EB-72AD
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

// uses-cert: stamp GOLD 8332-C9EE-B953-0FE7
void I2sLink::closeIfOpen()
{
    if (state_ == I2sLinkState::Open) {
        api_.close();
    }
}

// uses-cert: stamp GOLD FD13-024C-B1F1-E0F6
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

// uses-cert: stamp GOLD 3F12-37A9-55E4-7FC1
I2sStatus I2sLink::stop()
{
    closeIfOpen();
    state_ = I2sLinkState::Parked;
    return parkPins();
}

// uses-cert: stamp GOLD A658-CC91-E1A8-E091
I2sResult<FrameCount> I2sLink::write(std::span<const PcmFrame> frames)
{
    if (state_ != I2sLinkState::Open) {
        return std::unexpected(I2sError::NotOpen);
    }
    return api_.write(frames, kI2sIoTimeout);
}

// uses-cert: stamp GOLD 1EC7-FE47-3EE9-E93A
I2sResult<FrameCount> I2sLink::read(std::span<PcmFrame> buffer)
{
    if (state_ != I2sLinkState::Open) {
        return std::unexpected(I2sError::NotOpen);
    }
    return api_.read(buffer, kI2sIoTimeout);
}

}  // namespace aio
