// uses-cert: stamp-file GOLD E4ED-2973-F824-8EF4
/// @file
/// The I2S link state machine.
#include "aio/i2s_link.hpp"

#include "aio/audio_constants.hpp"

namespace aio {

// uses-cert: stamp GOLD DE09-E927-D1EB-81D0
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

// uses-cert: stamp GOLD 4A0D-3703-BA4A-1628
I2sStatus I2sLink::dropStaleChannel()
{
    if (state() != I2sLinkState::Stale) {
        return {};
    }
    return stop();
}

// uses-cert: stamp GOLD 4D1C-A59E-FD95-EC3B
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

// uses-cert: stamp GOLD C549-CB28-8302-221A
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

// uses-cert: stamp GOLD CB78-CC02-91DF-8F64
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

// uses-cert: stamp GOLD CA20-AE92-268F-4C46
void I2sLink::closeIfOpen()
{
    if (state_ == I2sLinkState::Open) {
        api_.close();
    }
}

// uses-cert: stamp GOLD 301E-AE50-8DCD-2B23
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

// uses-cert: stamp GOLD 59A9-E02C-A053-545B
I2sStatus I2sLink::stop()
{
    closeIfOpen();
    state_ = I2sLinkState::Parked;
    return parkPins();
}

// uses-cert: stamp GOLD 97D5-1980-D5C2-2150
I2sResult<FrameCount> I2sLink::write(std::span<const PcmFrame> frames)
{
    if (state() != I2sLinkState::Open) {
        return std::unexpected(I2sError::NotOpen);
    }
    return api_.write(frames, kI2sIoTimeout);
}

// uses-cert: stamp GOLD DBA0-06D0-A14F-E937
I2sResult<FrameCount> I2sLink::read(std::span<PcmFrame> buffer)
{
    if (state() != I2sLinkState::Open) {
        return std::unexpected(I2sError::NotOpen);
    }
    return api_.read(buffer, kI2sIoTimeout);
}

}  // namespace aio
