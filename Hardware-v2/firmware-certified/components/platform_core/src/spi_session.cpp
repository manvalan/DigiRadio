// uses-cert: stamp-file GOLD 8ED1-C84B-59C8-CFE6
/// @file
/// The audio SPI host and its devices, set up and taken down as a whole.

#include "platform/spi_session.hpp"

#include <algorithm>
#include <utility>

namespace platform {

namespace {

/// Place of a chip among the added devices.
// uses-cert: stamp GOLD 546F-D436-ACF5-84FB
std::size_t indexOf(SpiAudioChip chip) noexcept
{
    return static_cast<std::size_t>(std::to_underlying(chip));
}

/// Settings of a chip.
// uses-cert: stamp GOLD D499-34E8-4F70-5B05
const SpiDeviceConfig& configOf(const SpiAudioDevices& devices,
                                SpiAudioChip chip) noexcept
{
    return chip == SpiAudioChip::Tuner ? devices.tuner : devices.dsp;
}

}  // namespace

// uses-cert: stamp GOLD 5D6A-2D76-E63C-AA7B
SpiSession::SpiSession(ISpiHostApi& api,
                       const SharedSpiWiring& wiring) noexcept
    : api_(api), wiring_(wiring)
{
}

// uses-cert: stamp GOLD 7E94-8410-955C-1695
PlatformStatus SpiSession::reopen()
{
    return close()
        .and_then([this] { return initializeHost(); })
        .and_then([this] { return add(SpiAudioChip::Tuner); })
        .and_then([this] { return add(SpiAudioChip::Dsp); });
}

// uses-cert: stamp GOLD 8061-F7F2-1DFD-0FF4
PlatformResult<core::Size<core::bytes>> SpiSession::transfer(
    SpiAudioChip chip, const SpiFrame& frame)
{
    const auto& handle = handles_[indexOf(chip)];
    if (!handle) {
        return std::unexpected(PlatformError::NotPowered);
    }
    return api_.transfer(*handle, frame);
}

// uses-cert: stamp GOLD 7141-3545-F1EA-156A
PlatformStatus SpiSession::close()
{
    return remove(SpiAudioChip::Tuner)
        .and_then([this] { return remove(SpiAudioChip::Dsp); })
        .and_then([this]() -> PlatformStatus {
            if (!hostUp_) {
                return {};
            }
            const auto released = api_.release();
            hostUp_ = !released;
            return released;
        });
}

// uses-cert: stamp GOLD CA94-4433-1F08-405D
PlatformStatus SpiSession::initializeHost()
{
    const SpiBusSetup setup{
        wiring_.pins, std::max(wiring_.devices.tuner.maxTransfer,
                               wiring_.devices.dsp.maxTransfer)};
    const auto done = api_.initialize(setup);
    hostUp_ = done.has_value();
    return done;
}

// uses-cert: stamp GOLD 4D08-75B4-4570-C155
PlatformStatus SpiSession::add(SpiAudioChip chip)
{
    const auto added = api_.addDevice(configOf(wiring_.devices, chip));
    if (!added) {
        return std::unexpected(added.error());
    }
    handles_[indexOf(chip)] = *added;
    return {};
}

// uses-cert: stamp GOLD 9756-52A1-4E58-699B
PlatformStatus SpiSession::remove(SpiAudioChip chip)
{
    auto& handle = handles_[indexOf(chip)];
    if (!handle) {
        return {};
    }
    const auto removed = api_.removeDevice(*handle);
    if (removed) {
        handle.reset();
    }
    return removed;
}

}  // namespace platform
