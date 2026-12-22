// uses-cert: stamp-file GOLD FAD3-7AE6-F760-A680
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

// uses-cert: stamp GOLD 8D5E-6C43-6479-DD5D
const U3Look& U3BootLook::look()
{
    if (!found_) {
        found_.emplace(lookOnce());
    }
    return *found_;
}

// uses-cert: stamp GOLD 8CD5-B588-75FF-31C6
U3Look U3BootLook::lookOnce()
{
    if (!open()) {
        return unread(platform::PlatformError::NotPowered);
    }
    const auto added = parts_.spi.addDevice(kU3RawDevice);
    if (!added) {
        return unread(added.error());
    }
    const U3Look found = readThrough(*added);
    if (const auto removed = parts_.spi.removeDevice(*added); !removed) {
        return unread(removed.error());
    }
    return found;
}

// uses-cert: stamp GOLD 535D-7C9C-C22B-9795
platform::PlatformStatus U3BootLook::open()
{
    return parts_.pads.release().and_then(
        [this] { return parts_.spi.initialize(kU3BusSetup); });
}

// uses-cert: stamp GOLD 2F06-0271-82F1-DE09
U3Look U3BootLook::readThrough(platform::SpiHandleId id)
{
    RawU3Device device{parts_.spi, id};
    return probed({device, parts_.yield, parts_.clock});
}

}  // namespace storage
