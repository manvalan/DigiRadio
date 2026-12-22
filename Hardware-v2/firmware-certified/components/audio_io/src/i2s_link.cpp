// uses-cert: stamp-file GOLD C7CE-5ED6-C7EE-473E
/// @file
/// The I2S link state machine.
#include "aio/i2s_link.hpp"

#include "aio/audio_constants.hpp"

namespace aio {

// uses-cert: stamp GOLD AF97-81B5-C947-283B
I2sStatus I2sLink::start()
{
    const auto lock = guard_.forChange();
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

// uses-cert: stamp GOLD B24C-B4D7-6B78-9A61
I2sStatus I2sLink::dropStaleChannel()
{
    if (state() != I2sLinkState::Stale) {
        return {};
    }
    return shutDown();
}

// uses-cert: stamp GOLD 9A00-2E69-E400-C647
I2sLinkState I2sLink::state() const
{
    if (state_ != I2sLinkState::Open) {
        return state_;
    }
    const bool current = openedIn_.load() == conditions_.powerEpoch();
    if (!current || !conditions_.dspRunning()) {
        return I2sLinkState::Stale;
    }
    return I2sLinkState::Open;
}

// uses-cert: stamp GOLD 0C7F-B74B-FE5E-632C
I2sStatus I2sLink::openChannel(core::PowerEpoch now)
{
    if (api_.open(config_)) {
        openedIn_ = now;
        state_ = I2sLinkState::Open;
        return {};
    }
    const auto parked = parkPins();
    if (!parked) {
        return parked;
    }
    return std::unexpected(I2sError::OpenFailed);
}

// uses-cert: stamp GOLD CB85-36F0-2499-6802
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

// uses-cert: stamp GOLD 5605-04C2-7601-0E51
void I2sLink::closeIfOpen()
{
    if (state_ == I2sLinkState::Open) {
        api_.close();
    }
}

// uses-cert: stamp GOLD 66B5-3D34-AF04-24FE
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

// uses-cert: stamp GOLD 6F0C-33E1-4F3B-07D1
I2sStatus I2sLink::stop()
{
    const auto lock = guard_.forChange();
    return shutDown();
}

// uses-cert: stamp GOLD 0D64-6065-A260-3709
I2sStatus I2sLink::shutDown()
{
    closeIfOpen();
    state_ = I2sLinkState::Parked;
    return parkPins();
}

// uses-cert: stamp GOLD 1367-E8DD-A43B-33FA
I2sResult<FrameCount> I2sLink::write(std::span<const PcmFrame> frames)
{
    const auto lock = guard_.forTransfer();
    if (!lock) {
        return std::unexpected(I2sError::Busy);
    }
    if (state() != I2sLinkState::Open) {
        return std::unexpected(I2sError::NotOpen);
    }
    return api_.write(frames, kI2sIoTimeout);
}

// uses-cert: stamp GOLD 68AF-D080-3B86-3AB7
I2sResult<FrameCount> I2sLink::read(std::span<PcmFrame> buffer)
{
    const auto lock = guard_.forTransfer();
    if (!lock) {
        return std::unexpected(I2sError::Busy);
    }
    if (state() != I2sLinkState::Open) {
        return std::unexpected(I2sError::NotOpen);
    }
    return api_.read(buffer, kI2sIoTimeout);
}

}  // namespace aio
