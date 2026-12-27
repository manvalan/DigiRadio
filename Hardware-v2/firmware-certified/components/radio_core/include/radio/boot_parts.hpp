// uses-cert: stamp-file GOLD 8DC4-F64F-60CD-6A1B
/// @file
/// What a BootLoader is given and what it learns.
#pragma once

#include <cstdint>
#include <optional>

#include "core/id.hpp"
#include "platform/gpio_pin.hpp"
#include "radio/band.hpp"
#include "radio/image_source.hpp"
#include "radio/power_up_fallback.hpp"
#include "radio/post_boot_setup.hpp"
#include "radio/si_transport.hpp"
#include "radio/time_seams.hpp"

namespace radio {

/// Lines and time the boot uses. All must outlive the loader.
// uses-cert: stamp GOLD E222-7F7E-393B-7BF1
struct BootPorts {
    /// Commands to the chip.
    SiTransport& transport;
    /// Reset line of the chip, active low.
    platform::IGpioPin& rstb;
    /// Pauses of the boot.
    IDelay& delay;
    /// Time of the boot.
    const core::IMonotonicClock& clock;
    /// Configuration of the application that BOOT started.
    IPostBootSetup& setup;
    /// Asked once when a boot fails. The release has none: a failed boot
    /// is never run again.
    IPowerUpFallback* fallback = nullptr;
};

/// Images the boot loads. All must outlive the loader.
// uses-cert: stamp GOLD 49EC-6F87-E767-66BF
struct BootImages {
    /// Patch of the ROM of the chip.
    const IImageSource& patch;
    /// FM application.
    const IImageSource& fm;
    /// DAB application.
    const IImageSource& dab;

    /// Application image of a band.
    [[nodiscard]] const IImageSource& application(Band band) const noexcept;
};

/// Family of the chip revisions.
// uses-cert: stamp GOLD 0540-3C39-71EA-3292
struct ChipRevisionTag {
    /// One byte of the reply.
    using Rep = std::uint8_t;
};

/// Family of the ROM identifiers.
// uses-cert: stamp GOLD 04FF-5EF5-80A5-FA8C
struct RomIdTag {
    /// One byte of the reply.
    using Rep = std::uint8_t;
};

/// Family of the part numbers.
// uses-cert: stamp GOLD 15D8-A94C-825A-2F51
struct PartNumberTag {
    /// Two bytes of the reply.
    using Rep = std::uint16_t;
};

/// Revision of the chip.
using ChipRevision = core::Id<ChipRevisionTag>;

/// Identifier of the ROM of the chip.
using RomId = core::Id<RomIdTag>;

/// Part number, 4684 for the Si4684.
using PartNumber = core::Id<PartNumberTag>;

/// Answer of GET_PART_INFO.
// uses-cert: stamp GOLD 54BD-0F68-683C-1ED4
struct PartInfo {
    /// Revision of the chip.
    ChipRevision chipRevision;
    /// Identifier of its ROM.
    RomId romId;
    /// Its part number.
    PartNumber part;
};

/// What the last successful boot measured and read.
// uses-cert: stamp GOLD 0412-950A-5959-6F1E
struct BootReport {
    /// Time from reset to the running application.
    core::Delay<core::ms> duration{0};
    /// Empty when the chip did not answer GET_PART_INFO.
    std::optional<PartInfo> partInfo;
    /// Property the configuration stopped at, empty when none did.
    std::optional<PropertyId> rejectedProperty;
};

}  // namespace radio
