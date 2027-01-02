// uses-cert: stamp-file GOLD 37A2-7FDD-4C85-1729
/// @file
/// The sleep the Wi-Fi station should hold, chosen by the supply of the
/// board (R2b in elementi/rete-lenta-scheda1.md), and the port that asks it.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "boot/boot_error.hpp"
#include "boot/roam_types.hpp"

namespace boot {

/// Where the board takes its power from, as the Wi-Fi sleep reads it.
enum class SupplyKind : std::uint8_t {
    /// A power supply or a USB port on VBUS.
    External,
    /// The battery alone.
    Battery,
};

/// The sleep the station should hold on this supply. Awake only on an
/// external supply, where the 20-80 mA of an awake radio cost nothing: the
/// modem sleep held the packets for seconds on a slow mesh (R2). On battery,
/// or with the supply not read, the modem sleep of the driver. Pure.
[[nodiscard]] StationPowerSave wantedPowerSave(
    std::optional<SupplyKind> supply) noexcept;

/// The sleep the radio asks when it starts, before VBUS is read: that of a
/// supply not read. Pure.
[[nodiscard]] StationPowerSave startPowerSave() noexcept;

/// The station that is asked for a sleep.
// uses-cert: stamp GOLD BE53-0557-AB3F-7CE2
class IStationPowerSave {
public:
    /// Lets the concrete station release its resources.
    virtual ~IStationPowerSave() = default;

    /// Asks the radio for the sleep; PowerSaveFailed when it refuses.
    [[nodiscard]] virtual std::expected<void, BootError> apply(
        StationPowerSave mode) = 0;
};

/// Asks the station for the sleep the supply wants, only when it differs
/// from the last one the station took: a refused sleep is asked again at
/// the next look.
// uses-cert: stamp GOLD 8FE2-4F36-A023-6DF4
class PowerSaveFollower {
public:
    /// The station outlives the follower; nothing is asked yet.
    explicit PowerSaveFollower(IStationPowerSave& station) noexcept;

    /// Looks at the supply once and asks the sleep it wants, if needed.
    void follow(std::optional<SupplyKind> supply);

private:
    IStationPowerSave& station_;
    /// The last sleep the station took; nothing before the first.
    std::optional<StationPowerSave> taken_;
};

}  // namespace boot
