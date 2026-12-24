// uses-cert: stamp-file GOLD 1303-FBBC-A6FE-187E
/// @file
/// The audio SPI host and its devices, set up and taken down as a whole.

#include "platform/spi_session.hpp"

#include <algorithm>
#include <utility>

namespace platform {

namespace {

/// Place of a chip among the added devices.
// uses-cert: stamp GOLD 36C5-D919-B013-853A
std::size_t indexOf(SpiAudioChip chip) noexcept
{
    return static_cast<std::size_t>(std::to_underlying(chip));
}

/// Settings of a chip.
// uses-cert: stamp GOLD 5294-9F61-6BE6-28BA
const SpiDeviceConfig& configOf(const SpiAudioDevices& devices,
                                SpiAudioChip chip) noexcept
{
    return chip == SpiAudioChip::Tuner ? devices.tuner : devices.dsp;
}

}  // namespace

// uses-cert: stamp GOLD CF37-B072-B6FE-126F
SpiSession::SpiSession(ISpiHostApi& api,
                       const SharedSpiWiring& wiring) noexcept
    : api_(api), wiring_(wiring)
{
}

// uses-cert: stamp GOLD 1FED-82CF-94B8-D59F
PlatformStatus SpiSession::reopen()
{
    return close()
        .and_then([this] { return initializeHost(); })
        .and_then([this] { return add(SpiAudioChip::Tuner); })
        .and_then([this] { return add(SpiAudioChip::Dsp); });
}

// uses-cert: stamp GOLD 2564-FA12-FEF9-857B
PlatformResult<core::Size<core::bytes>> SpiSession::transfer(
    SpiAudioChip chip, const SpiFrame& frame)
{
    const auto& handle = handles_[indexOf(chip)];
    if (!handle) {
        return std::unexpected(PlatformError::NotPowered);
    }
    return api_.transfer(*handle, frame);
}

// uses-cert: stamp GOLD D512-AA03-2A1A-C060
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

// uses-cert: stamp GOLD 0E84-AB60-0557-E491
PlatformStatus SpiSession::initializeHost()
{
    const SpiBusSetup setup{
        wiring_.pins, std::max(wiring_.devices.tuner.maxTransfer,
                               wiring_.devices.dsp.maxTransfer)};
    const auto done = api_.initialize(setup);
    hostUp_ = done.has_value();
    return done;
}

// uses-cert: stamp GOLD 6CF7-5961-9FD7-11DE
PlatformStatus SpiSession::add(SpiAudioChip chip)
{
    const auto added = api_.addDevice(configOf(wiring_.devices, chip));
    if (!added) {
        return std::unexpected(added.error());
    }
    handles_[indexOf(chip)] = *added;
    return {};
}

// uses-cert: stamp GOLD 4362-D76C-A2A1-C1AD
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
