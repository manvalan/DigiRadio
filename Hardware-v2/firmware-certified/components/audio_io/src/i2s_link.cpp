// uses-cert: stamp-file GOLD 2C36-A508-C553-9480
/// @file
/// The I2S link state machine.
#include "aio/i2s_link.hpp"

#include "aio/audio_constants.hpp"

namespace aio {

// uses-cert: stamp GOLD BDE6-C471-5C0C-20EC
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

// uses-cert: stamp GOLD 9691-9039-1F3D-3363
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

// uses-cert: stamp GOLD DFB8-5653-DB18-7AC8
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

// uses-cert: stamp GOLD 8CC6-D424-4C30-4E26
void I2sLink::closeIfOpen()
{
    if (state_ == I2sLinkState::Open) {
        api_.close();
    }
}

// uses-cert: stamp GOLD C9D5-F302-AA3E-4929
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

// uses-cert: stamp GOLD C477-C012-C6CE-44EC
I2sStatus I2sLink::stop()
{
    closeIfOpen();
    state_ = I2sLinkState::Parked;
    return parkPins();
}

// uses-cert: stamp GOLD 07A1-2360-BB54-1772
I2sResult<std::size_t> I2sLink::write(std::span<const std::int32_t> samples)
{
    if (state_ != I2sLinkState::Open) {
        return std::unexpected(I2sError::NotOpen);
    }
    return api_.write(samples, kI2sIoTimeoutMs);
}

// uses-cert: stamp GOLD 1982-0DFB-4ADD-CC7B
I2sResult<std::size_t> I2sLink::read(std::span<std::int32_t> buffer)
{
    if (state_ != I2sLinkState::Open) {
        return std::unexpected(I2sError::NotOpen);
    }
    return api_.read(buffer, kI2sIoTimeoutMs);
}

}  // namespace aio
