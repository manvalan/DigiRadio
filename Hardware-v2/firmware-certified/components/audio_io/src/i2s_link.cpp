// uses-cert: stamp-file GOLD 457C-69D7-8B12-D23F
/// @file
/// The I2S link state machine.
#include "aio/i2s_link.hpp"

#include "aio/audio_constants.hpp"

namespace aio {

// uses-cert: stamp GOLD 1C98-7212-91D9-C856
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

// uses-cert: stamp GOLD 6352-41C4-5C88-B001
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

// uses-cert: stamp GOLD 1BA8-35C2-C1F6-0852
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

// uses-cert: stamp GOLD 1789-E86D-8B28-C2E8
void I2sLink::closeIfOpen()
{
    if (state_ == I2sLinkState::Open) {
        api_.close();
    }
}

// uses-cert: stamp GOLD 2F7F-CBAE-0056-A44F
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

// uses-cert: stamp GOLD DD28-2AF1-8E26-420C
I2sStatus I2sLink::stop()
{
    closeIfOpen();
    state_ = I2sLinkState::Parked;
    return parkPins();
}

// uses-cert: stamp GOLD EF7A-78D0-91E1-7480
I2sResult<std::size_t> I2sLink::write(std::span<const std::int32_t> samples)
{
    if (state_ != I2sLinkState::Open) {
        return std::unexpected(I2sError::NotOpen);
    }
    return api_.write(samples, kI2sIoTimeoutMs);
}

}  // namespace aio
