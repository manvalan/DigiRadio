// uses-cert: stamp-file GOLD 61CD-C0B1-FDDF-4405
/// @file
/// Open, add, probe, remove.
#include "storage/u3_boot_look.hpp"

#include <expected>

#include "platform/spi_device.hpp"
#include "storage/flash_bring_up.hpp"
#include "storage/u3_constants.hpp"
#include "storage/u3_prober.hpp"

namespace storage {
namespace {

/// The added device of U3 as the driver of the flash sees it.
// uses-cert: stamp GOLD BA2E-CD1E-EDA4-D204
class RawU3Device final : public platform::ISpiDevice {
public:
    // uses-cert: stamp GOLD 73BE-AD89-C6FC-3B83
    RawU3Device(platform::ISpiHostApi& spi, platform::SpiHandleId id) noexcept
        : spi_{spi}, id_{id}
    {
    }

    // uses-cert: stamp GOLD 131E-0538-398D-00FD
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) override
    {
        return spi_.transfer(id_, {out, in});
    }

private:
    platform::ISpiHostApi& spi_;
    platform::SpiHandleId id_;
};

/// A look that read nothing.
// uses-cert: stamp GOLD AAD7-74A4-AB64-F185
U3Look unread(platform::PlatformError error) noexcept
{
    return {std::unexpected{error}, {}, U3Probe::failed()};
}

/// Probes with drivers that live only as long as this call.
// uses-cert: stamp GOLD 04EC-C082-2617-042D
U3Look probed(const SpiNorFlash::Parts& wiring)
{
    SpiNorFlash flash{wiring};
    FlashBringUp bringUp{wiring};
    const U3Probe probe = U3Prober{flash, bringUp}.probe();
    const FlashIdentity identity = flash.identity();
    platform::PlatformStatus outcome{};
    if (probe.status() != ProbeStatus::Read || !identity.part) {
        outcome = std::unexpected{platform::PlatformError::BadArgument};
    }
    return {outcome, identity, probe};
}

}  // namespace

// uses-cert: stamp GOLD 3D2D-242D-1845-FF0A
const U3Look& U3BootLook::look()
{
    if (!found_) {
        found_.emplace(lookOnce());
    }
    return *found_;
}

// uses-cert: stamp GOLD A3C9-DB72-B354-8781
U3Look U3BootLook::lookOnce()
{
    const auto idle = open();
    if (!idle) {
        return unread(platform::PlatformError::NotPowered);
    }
    const auto added = parts_.spi.addDevice(kU3RawDevice);
    if (!added) {
        return unread(added.error());
    }
    U3Look found = readThrough(*added);
    if (const auto removed = parts_.spi.removeDevice(*added); !removed) {
        return unread(removed.error());
    }
    found.idle = *idle;
    return found;
}

// uses-cert: stamp GOLD 6C17-F8EA-D659-19F7
platform::PlatformResult<DoSample> U3BootLook::open()
{
    const auto idle = parts_.pads.recover();
    if (!idle) {
        return idle;
    }
    const auto opened = parts_.pads.release().and_then(
        [this] { return parts_.spi.initialize(kU3BusSetup); });
    if (!opened) {
        return std::unexpected{opened.error()};
    }
    return idle;
}

// uses-cert: stamp GOLD E699-6BF0-3BCD-A2BD
U3Look U3BootLook::readThrough(platform::SpiHandleId id)
{
    RawU3Device device{parts_.spi, id};
    return probed({device, parts_.yield, parts_.clock});
}

}  // namespace storage
