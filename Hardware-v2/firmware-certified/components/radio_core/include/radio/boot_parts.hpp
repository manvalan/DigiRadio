// uses-cert: stamp-file GOLD B505-86BE-8D4A-EDF6
/// @file
/// What a BootLoader is given and what it learns.
#pragma once

#include <cstdint>
#include <optional>

#include "platform/gpio_pin.hpp"
#include "radio/band.hpp"
#include "radio/image_source.hpp"
#include "radio/post_boot_setup.hpp"
#include "radio/si_transport.hpp"
#include "radio/time_seams.hpp"

namespace radio {

/// Lines and time the boot uses. All must outlive the loader.
// uses-cert: stamp GOLD 22EC-51D9-2646-C5CD
struct BootPorts {
    /// Commands to the chip.
    SiTransport& transport;
    /// Reset line of the chip, active low.
    platform::IGpioPin& rstb;
    /// Pauses of the boot.
    IDelay& delay;
    /// Time of the boot.
    const IClockMs& clock;
    /// Configuration of the application that BOOT started.
    IPostBootSetup& setup;
};

/// Images the boot loads. All must outlive the loader.
// uses-cert: stamp GOLD 3570-B3DC-57EC-4846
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

/// Answer of GET_PART_INFO.
// uses-cert: stamp GOLD 8595-F837-CE0F-A009
struct PartInfo {
    /// Revision of the chip.
    std::uint8_t chipRevision;
    /// Identifier of its ROM.
    std::uint8_t romId;
    /// Part number, 4684 for the Si4684.
    std::uint16_t part;
};

/// What the last successful boot measured and read.
// uses-cert: stamp GOLD CBCB-B669-ACF6-B1A2
struct BootReport {
    /// Time from reset to the running application, in milliseconds.
    std::uint64_t durationMs = 0;
    /// Empty when the chip did not answer GET_PART_INFO.
    std::optional<PartInfo> partInfo;
    /// Property the configuration stopped at, empty when none did.
    std::optional<PropertyId> rejectedProperty;
};

}  // namespace radio
