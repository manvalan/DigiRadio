// uses-cert: stamp-file GOLD D1DF-FEDB-67FD-455B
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

// uses-cert: stamp GOLD F95A-775A-0458-82F5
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

// uses-cert: stamp GOLD 3B73-B6BB-0D8A-9F82
EspResult<void> EspI2sLink::setUp(const aio::I2sLinkConfig& config)
{
    return api_.initStd(I2sDirection::Transmit, config)
        .and_then([this, &config] {
            return api_.initStd(I2sDirection::Receive, config);
        })
        .and_then([this] { return enableBoth(); });
}

// uses-cert: stamp GOLD D526-715F-DA81-81C2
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

// uses-cert: stamp GOLD D215-A6BB-E978-B37D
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

// uses-cert: stamp GOLD 718A-1D70-3EED-3F63
void EspI2sLink::deleteBoth()
{
    api_.deleteChannel(I2sDirection::Transmit);
    api_.deleteChannel(I2sDirection::Receive);
}

// uses-cert: stamp GOLD D630-30D6-30B7-F560
aio::I2sResult<std::size_t> EspI2sLink::write(
    std::span<const std::int32_t> samples, std::uint32_t timeoutMs)
{
    if (!open_) {
        return std::unexpected(aio::I2sError::NotOpen);
    }
    return samplesOf(api_.write(samples, timeoutMs));
}

// uses-cert: stamp GOLD F811-C320-C35E-2BAE
aio::I2sResult<std::size_t> EspI2sLink::read(
    std::span<std::int32_t> buffer, std::uint32_t timeoutMs)
{
    if (!open_) {
        return std::unexpected(aio::I2sError::NotOpen);
    }
    return samplesOf(api_.read(buffer, timeoutMs));
}

}  // namespace aio_shell
