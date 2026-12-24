// uses-cert: stamp-file GOLD 6659-9A21-3B21-4786
/// @file
/// What the Bluetooth task does each period.
#pragma once

#include "core/periodic.hpp"

namespace bt_api {

/// The service of the module first, then the connections by itself.
// uses-cert: stamp GOLD B3B5-0F72-1C90-3BC3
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
