// uses-cert: stamp-file GOLD B41C-B935-04FC-29CD
/// @file
/// Life cycle and transfers of the ESP-IDF I2S link.
#include "audio_shell/esp_i2s_link.hpp"

#include "audio_shell/esp_i2s_error.hpp"

namespace aio_shell {
namespace {

/// Whole frames in an amount of bytes.
// uses-cert: stamp GOLD 40D5-337E-273E-87F0
aio::FrameCount framesOf(core::Size<core::bytes> moved) noexcept
{
    return aio::FrameCount{
        static_cast<std::size_t>(moved.value()) / sizeof(aio::PcmFrame)};
}

/// Frames that moved, or the link error of the transfer.
// uses-cert: stamp GOLD 518B-6514-CB99-24EB
aio::I2sResult<aio::FrameCount> movedFramesOf(
    const EspResult<core::Size<core::bytes>>& moved) noexcept
{
    if (!moved) {
        return std::unexpected(i2sErrorOf(moved.error()));
    }
    return framesOf(*moved);
}

}  // namespace

// uses-cert: stamp GOLD C98A-5C4D-C1D1-29B4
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

// uses-cert: stamp GOLD AEAA-D0E3-0E65-F7C8
EspResult<void> EspI2sLink::setUp(const aio::I2sLinkConfig& config)
{
    return api_.initStd(I2sDirection::Transmit, config)
        .and_then([this, &config] {
            return api_.initStd(I2sDirection::Receive, config);
        })
        .and_then([this] { return enableBoth(); });
}

// uses-cert: stamp GOLD A867-2449-B39D-2DBA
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

// uses-cert: stamp GOLD 6356-0F5D-CF09-7F6C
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

// uses-cert: stamp GOLD 3985-F1E8-A795-2806
void EspI2sLink::deleteBoth()
{
    api_.deleteChannel(I2sDirection::Transmit);
    api_.deleteChannel(I2sDirection::Receive);
}

// uses-cert: stamp GOLD 234E-700E-DA75-9F1A
aio::I2sResult<aio::FrameCount> EspI2sLink::write(
    std::span<const aio::PcmFrame> frames, core::Delay<core::ms> timeout)
{
    if (!open_) {
        return std::unexpected(aio::I2sError::NotOpen);
    }
    return movedFramesOf(api_.write(frames, timeout));
}

// uses-cert: stamp GOLD 6EB7-8F82-3B2D-3512
aio::I2sResult<aio::FrameCount> EspI2sLink::read(
    std::span<aio::PcmFrame> buffer, core::Delay<core::ms> timeout)
{
    if (!open_) {
        return std::unexpected(aio::I2sError::NotOpen);
    }
    return movedFramesOf(api_.read(buffer, timeout));
}

}  // namespace aio_shell
