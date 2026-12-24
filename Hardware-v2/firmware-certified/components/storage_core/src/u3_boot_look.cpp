// uses-cert: stamp-file GOLD 3B51-D515-93C6-155B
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
// uses-cert: stamp GOLD C0BB-F5EF-0A80-9C8F
class RawU3Device final : public platform::ISpiDevice {
public:
    // uses-cert: stamp GOLD CDE8-6C07-C5B6-D31D
    RawU3Device(platform::ISpiHostApi& spi, platform::SpiHandleId id) noexcept
        : spi_{spi}, id_{id}
    {
    }

    // uses-cert: stamp GOLD 3378-9EF5-2B2F-8B8C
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
// uses-cert: stamp GOLD 83DD-1216-AFB6-C800
U3Look unread(platform::PlatformError error) noexcept
{
    return {std::unexpected{error}, {}, U3Probe::failed()};
}

/// Probes with drivers that live only as long as this call.
// uses-cert: stamp GOLD C587-C5AE-546B-89E0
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

// uses-cert: stamp GOLD 6F25-E74B-852F-477A
const U3Look& U3BootLook::look()
{
    if (!found_) {
        found_.emplace(lookOnce());
    }
    return *found_;
}

// uses-cert: stamp GOLD 2011-DB1D-B21A-C3AB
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

// uses-cert: stamp GOLD DE1F-4936-AEAF-1DEF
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

// uses-cert: stamp GOLD 9C3A-8E82-2FE2-5182
U3Look U3BootLook::readThrough(platform::SpiHandleId id)
{
    RawU3Device device{parts_.spi, id};
    return probed({device, parts_.yield, parts_.clock});
}

}  // namespace storage
