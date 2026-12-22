// uses-cert: stamp-file GOLD 15F0-A8BE-B4D3-B9D6
/// @file
/// The I2S link state machine.
#include "aio/i2s_link.hpp"

#include "aio/audio_constants.hpp"

namespace aio {

// uses-cert: stamp GOLD DE0B-22FF-BD89-8E61
I2sStatus I2sLink::start()
{
    if (!conditions_.optionEnabled()) {
        return disable();
    }
    const core::PowerEpoch now = conditions_.powerEpoch();
    const auto dropped = dropStaleChannel();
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

// uses-cert: stamp GOLD 3C2B-52D8-2D92-2A26
I2sStatus I2sLink::dropStaleChannel()
{
    if (state() != I2sLinkState::Stale) {
        return {};
    }
    return stop();
}

// uses-cert: stamp GOLD 4092-9DDF-1CD8-BA8D
I2sLinkState I2sLink::state() const
{
    if (state_ != I2sLinkState::Open) {
        return state_;
    }
    const bool current = openedIn_ == conditions_.powerEpoch();
    if (!current || !conditions_.dspRunning()) {
        return I2sLinkState::Stale;
    }
    return I2sLinkState::Open;
}

// uses-cert: stamp GOLD A88F-49A9-B268-2FCC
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

// uses-cert: stamp GOLD FE83-FAE6-892D-5C76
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

// uses-cert: stamp GOLD 0E2B-0EBD-3CBE-D9F1
void I2sLink::closeIfOpen()
{
    if (state_ == I2sLinkState::Open) {
        api_.close();
    }
}

// uses-cert: stamp GOLD AE2D-9135-1787-AC24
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

// uses-cert: stamp GOLD B9EE-DC94-37C6-F9FC
I2sStatus I2sLink::stop()
{
    closeIfOpen();
    state_ = I2sLinkState::Parked;
    return parkPins();
}

// uses-cert: stamp GOLD F40E-60FB-1507-AC45
I2sResult<FrameCount> I2sLink::write(std::span<const PcmFrame> frames)
{
    if (state() != I2sLinkState::Open) {
        return std::unexpected(I2sError::NotOpen);
    }
    return api_.write(frames, kI2sIoTimeout);
}

// uses-cert: stamp GOLD 0A58-7168-62D4-C877
I2sResult<FrameCount> I2sLink::read(std::span<PcmFrame> buffer)
{
    if (state() != I2sLinkState::Open) {
        return std::unexpected(I2sError::NotOpen);
    }
    return api_.read(buffer, kI2sIoTimeout);
}

}  // namespace aio
