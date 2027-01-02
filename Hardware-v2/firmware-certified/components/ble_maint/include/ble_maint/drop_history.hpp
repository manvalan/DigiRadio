// uses-cert: stamp-file GOLD ED5A-F24D-412D-2D35
/// @file
/// The latest losses of the address of the station.
#pragma once

#include <array>
#include <cstddef>
#include <optional>

#include "ble_maint/ble_window_constants.hpp"
#include "core/point.hpp"

namespace ble_maint {

/// Keeps the instants of the last kBleUnstableDrops losses of the address,
/// the newest in place of the oldest.
// uses-cert: stamp GOLD 52D7-96BD-E2C5-9761
class DropHistory {
public:
    /// A loss of the address at this instant.
    void note(core::Instant<core::ms> at) noexcept;

    /// How many of the kept losses are less than `window` old at `now`.
    [[nodiscard]] std::size_t countWithin(
        core::Delay<core::ms> window,
        core::Instant<core::ms> now) const noexcept;

private:
    std::array<std::optional<core::Instant<core::ms>>, kBleUnstableDrops>
        drops_{};
    std::size_t next_ = 0;
};

}  // namespace ble_maint
