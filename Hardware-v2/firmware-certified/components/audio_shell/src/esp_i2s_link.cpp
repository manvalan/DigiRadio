// uses-cert: stamp-file GOLD 0E2E-BBF1-F062-2835
/// @file
/// Life cycle and transfers of the ESP-IDF I2S link.
#include "audio_shell/esp_i2s_link.hpp"

#include "audio_shell/esp_i2s_error.hpp"

namespace aio_shell {
namespace {

/// Whole frames in an amount of bytes.
// uses-cert: stamp GOLD 3575-5635-2698-BA94
aio::FrameCount framesOf(core::Size<core::bytes> moved) noexcept
{
    return aio::FrameCount{
        static_cast<std::size_t>(moved.value()) / sizeof(aio::PcmFrame)};
}

/// Frames that moved, or the link error of the transfer.
// uses-cert: stamp GOLD 86AB-E932-D661-10D1
aio::I2sResult<aio::FrameCount> movedFramesOf(
    const EspResult<core::Size<core::bytes>>& moved) noexcept
{
    if (!moved) {
        return std::unexpected(i2sErrorOf(moved.error()));
    }
    return framesOf(*moved);
}

}  // namespace

// uses-cert: stamp GOLD F16F-C298-2CC4-4985
aio::I2sStatus EspI2sLink::open(const aio::I2sLinkConfig& config)
{
    if (open_ || !api_.newSlaveChannel()) {
        return std::unexpected(aio::I2sError::OpenFailed);
    }
    if (!setUp(config)) {
        deleteBoth();
        return std::unexpected(aio::I2sError::OpenFailed);
    }
    open_ = true;
    return {};
}

// uses-cert: stamp GOLD 24F3-C7C7-11A1-81B5
EspResult<void> EspI2sLink::setUp(const aio::I2sLinkConfig& config)
{
    return api_.initStd(I2sDirection::Transmit, config)
        .and_then([this, &config] {
            return api_.initStd(I2sDirection::Receive, config);
        })
        .and_then([this] { return enableBoth(); });
}

// uses-cert: stamp GOLD 8E4C-0027-E915-557F
EspResult<void> EspI2sLink::enableBoth()
{
    const auto transmitting = api_.enable(I2sDirection::Transmit);
    if (!transmitting) {
        return transmitting;
    }
    const auto receiving = api_.enable(I2sDirection::Receive);
    if (!receiving) {
        api_.disable(I2sDirection::Transmit);
    }
    return receiving;
}

// uses-cert: stamp GOLD 10FA-C5DB-6624-96BB
void EspI2sLink::close()
{
    if (!open_) {
        return;
    }
    api_.disable(I2sDirection::Transmit);
    api_.disable(I2sDirection::Receive);
    deleteBoth();
    open_ = false;
}

// uses-cert: stamp GOLD CFD7-0F5F-A328-CAC0
void EspI2sLink::deleteBoth()
{
    api_.deleteChannel(I2sDirection::Transmit);
    api_.deleteChannel(I2sDirection::Receive);
}

// uses-cert: stamp GOLD B50E-A9C0-4320-9DC5
aio::I2sResult<aio::FrameCount> EspI2sLink::write(
    std::span<const aio::PcmFrame> frames, core::Delay<core::ms> timeout)
{
    if (!open_) {
        return std::unexpected(aio::I2sError::NotOpen);
    }
    return movedFramesOf(api_.write(frames, timeout));
}

// uses-cert: stamp GOLD CAAD-EEA6-95C3-0D43
aio::I2sResult<aio::FrameCount> EspI2sLink::read(
    std::span<aio::PcmFrame> buffer, core::Delay<core::ms> timeout)
{
    if (!open_) {
        return std::unexpected(aio::I2sError::NotOpen);
    }
    return movedFramesOf(api_.read(buffer, timeout));
}

}  // namespace aio_shell
