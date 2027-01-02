// uses-cert: stamp-file GOLD DFF1-4E9D-5A32-8C24
/// @file
/// How stable the network of the station is, from its address alone.
#pragma once

#include <cstdint>
#include <optional>

#include "ble_maint/advertising_policy.hpp"
#include "ble_maint/drop_history.hpp"
#include "core/point.hpp"

namespace ble_maint {

/// What the address of the station tells about the network.
enum class NetworkHealth : std::uint8_t {
    /// No address for kBleOpenAfterDown or longer.
    Down,
    /// kBleUnstableDrops losses of the address within kBleUnstableWindow,
    /// the last one less than kBleUnstableHold ago.
    Unstable,
    /// An address for less than kBleCloseAfterStable, or none for less than
    /// kBleOpenAfterDown.
    Settling,
    /// An address for kBleCloseAfterStable or longer.
    Stable,
};

/// Follows the address of the station: when it changed last, and how often
/// it was lost. A station that never had an address has lost nothing.
// uses-cert: stamp GOLD CB2F-10F8-5F69-204C
class LinkStability {
public:
    /// The link as sampled at this instant.
    void observe(LinkState link, core::Instant<core::ms> at);

    /// What the samples so far tell at `now`.
    [[nodiscard]] NetworkHealth healthAt(core::Instant<core::ms> now) const;

private:
    void noteDrop(core::Instant<core::ms> at);
    [[nodiscard]] bool unstableAt(core::Instant<core::ms> now) const;

    DropHistory drops_;
    std::optional<LinkState> link_;
    core::Instant<core::ms> since_{core::Delay<core::ms>{0}};
    std::optional<core::Instant<core::ms>> lastUnstable_;
};

}  // namespace ble_maint
