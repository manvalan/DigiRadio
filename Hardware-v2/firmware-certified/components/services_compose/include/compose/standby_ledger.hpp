// uses-cert: stamp-file GOLD E515-0C37-E10C-B65E
/// @file
/// Remembers whether the radio is in standby, for who may not ask the
/// selector without waiting.
#pragma once

#include <atomic>
#include <expected>
#include <mutex>

#include "svc/analog_cycle.hpp"
#include "svc/source_control.hpp"

namespace compose {

/// The standby every actor uses; it records what succeeded.
// uses-cert: stamp GOLD B8AB-38D2-4635-C06A
class StandbyLedger final : public svc::IStandby {
public:
    /// Both must outlive this.
    StandbyLedger(svc::IStandby& standby,
                  const svc::IAnalogCycle& analog) noexcept;

    /// Enters through the selector and records it.
    [[nodiscard]] std::expected<void, svc::SourceError> enter() override;

    /// Leaves through the selector and records it.
    [[nodiscard]] std::expected<void, svc::SourceError> leave() override;

    /// True from a successful enter until leave or the next power-off; any
    /// task may ask and none waits.
    [[nodiscard]] bool held() const;

private:
    svc::IStandby& standby_;
    const svc::IAnalogCycle& analog_;
    std::atomic<bool> held_{false};
    std::atomic<core::PowerEpoch> epoch_{core::PowerEpoch::first()};
    std::mutex order_;
};

}  // namespace compose
