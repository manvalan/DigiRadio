// uses-cert: stamp-file GOLD 63B1-3FCD-E38C-B46A
/// @file
/// The power an update needs, read from the battery latch of the power
/// side, which is built after the routes.
#pragma once

#include <atomic>

#include "boot/update_power.hpp"
#include "power/battery_state.hpp"

namespace composition {

/// Says TooLow while the latch holds updates. Until attach() there is no
/// reading yet, so the answer is Enough, as for an Unknown battery: the
/// rule refuses only a battery known to be low.
// uses-cert: stamp GOLD 1F79-C714-9D7B-3257
class BatteryUpdatePower final : public boot::IUpdatePower {
public:
    /// Reads the latch from now on; it must outlive this source.
    void attach(const power::BatteryLatch& latch) noexcept;

    /// TooLow while the attached latch holds updates, else Enough.
    [[nodiscard]] boot::UpdatePower now() const noexcept override;

private:
    /// Written once by the start, read by the HTTP task.
    std::atomic<const power::BatteryLatch*> latch_{nullptr};
};

}  // namespace composition
