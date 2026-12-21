// uses-cert: stamp-file GOLD 802B-3721-34CB-BC01
/// @file
/// Life cycle and transfers of the ESP-IDF I2S link.
#include "audio_shell/esp_i2s_link.hpp"

#include "audio_shell/esp_i2s_error.hpp"

namespace aio_shell {
namespace {

/// Samples that moved, or the link error of the transfer.
// uses-cert: stamp GOLD C5EA-BA77-4EB1-578F
aio::I2sResult<std::size_t> samplesOf(
    const EspResult<std::size_t>& bytes) noexcept
{
    if (!bytes) {
        return std::unexpected(i2sErrorOf(bytes.error()));
    }
    return *bytes / sizeof(std::int32_t);
}

}  // namespace

// uses-cert: stamp GOLD F1B6-BC07-279C-93E4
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

// uses-cert: stamp GOLD 0B4A-C3D2-C4EE-433A
EspResult<void> EspI2sLink::setUp(const aio::I2sLinkConfig& config)
{
    return api_.initStd(I2sDirection::Transmit, config)
        .and_then([this, &config] {
            return api_.initStd(I2sDirection::Receive, config);
        })
        .and_then([this] { return enableBoth(); });
}

// uses-cert: stamp GOLD A22C-F7A4-E89C-7398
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

// uses-cert: stamp GOLD 5FA9-D854-D05F-1BC4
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

// uses-cert: stamp GOLD BA4C-C83F-88AF-8FE1
void EspI2sLink::deleteBoth()
{
    api_.deleteChannel(I2sDirection::Transmit);
    api_.deleteChannel(I2sDirection::Receive);
}

// uses-cert: stamp GOLD 5BBD-58B3-1766-1CC6
aio::I2sResult<std::size_t> EspI2sLink::write(
    std::span<const std::int32_t> samples, core::Delay<core::ms> timeout)
{
    if (!open_) {
        return std::unexpected(aio::I2sError::NotOpen);
    }
    return samplesOf(api_.write(samples, timeout));
}

// uses-cert: stamp GOLD 5670-1A52-CB70-F2A3
aio::I2sResult<std::size_t> EspI2sLink::read(
    std::span<std::int32_t> buffer, core::Delay<core::ms> timeout)
{
    if (!open_) {
        return std::unexpected(aio::I2sError::NotOpen);
    }
    return samplesOf(api_.read(buffer, timeout));
}

}  // namespace aio_shell
