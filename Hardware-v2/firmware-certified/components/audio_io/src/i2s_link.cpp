// uses-cert: stamp-file GOLD B87D-5202-D99B-F4AE
/// @file
/// The I2S link state machine.
#include "aio/i2s_link.hpp"

#include "aio/audio_constants.hpp"

namespace aio {

// uses-cert: stamp GOLD BF0F-005D-D50B-8A0B
I2sStatus I2sLink::start()
{
    if (!conditions_.optionEnabled()) {
        return disable();
    }
    const core::PowerEpoch now = conditions_.powerEpoch();
    const auto dropped = dropStaleChannel(now);
    if (!dropped) {
        return dropped;
    }
    if (!conditions_.dspRunning()) {
        return std::unexpected(I2sError::NotReady);
    }
    if (state_ == I2sLinkState::Open) {
        return {};
    }
    return openChannel(now);
}

// uses-cert: stamp GOLD 1570-6D01-4915-C1A0
I2sStatus I2sLink::dropStaleChannel(core::PowerEpoch now)
{
    const bool current = openedIn_ == now && conditions_.dspRunning();
    if (state_ != I2sLinkState::Open || current) {
        return {};
    }
    return stop();
}

// uses-cert: stamp GOLD B97F-541C-E3BA-643A
I2sStatus I2sLink::openChannel(core::PowerEpoch now)
{
    if (api_.open(config_)) {
        state_ = I2sLinkState::Open;
        openedIn_ = now;
        return {};
    }
    const auto parked = parkPins();
    if (!parked) {
        return parked;
    }
    return std::unexpected(I2sError::OpenFailed);
}

// uses-cert: stamp GOLD 1752-B09B-2D02-24C2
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

// uses-cert: stamp GOLD AA44-B6A3-11AD-1DCF
void I2sLink::closeIfOpen()
{
    if (state_ == I2sLinkState::Open) {
        api_.close();
    }
}

// uses-cert: stamp GOLD DC08-37BF-9F9A-6E6D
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

// uses-cert: stamp GOLD A354-A8AB-0838-FD20
I2sStatus I2sLink::stop()
{
    closeIfOpen();
    state_ = I2sLinkState::Parked;
    return parkPins();
}

// uses-cert: stamp GOLD 7127-6601-CB8D-8EDA
I2sResult<FrameCount> I2sLink::write(std::span<const PcmFrame> frames)
{
    if (state_ != I2sLinkState::Open) {
        return std::unexpected(I2sError::NotOpen);
    }
    return api_.write(frames, kI2sIoTimeout);
}

// uses-cert: stamp GOLD 5B37-4F5F-3F15-2A20
I2sResult<FrameCount> I2sLink::read(std::span<PcmFrame> buffer)
{
    if (state_ != I2sLinkState::Open) {
        return std::unexpected(I2sError::NotOpen);
    }
    return api_.read(buffer, kI2sIoTimeout);
}

}  // namespace aio
