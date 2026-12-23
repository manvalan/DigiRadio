// uses-cert: stamp-file GOLD 1AEA-7572-AD97-AC82
/// @file
/// What the Bluetooth task does each period.
#pragma once

#include "core/periodic.hpp"

namespace bt_api {

/// The service of the module first, then the connections by itself.
// uses-cert: stamp GOLD 44CD-0C7A-51F5-B124
class BtTaskBody final : public core::IPeriodic {
public:
    /// Ticks both, which outlive it.
    BtTaskBody(core::IPeriodic& service,
               core::IPeriodic& reconnect) noexcept;

    /// One period.
    void tick(core::Instant<core::ms> now) override;

private:
    core::IPeriodic& service_;
    core::IPeriodic& reconnect_;
};

}  // namespace bt_api
