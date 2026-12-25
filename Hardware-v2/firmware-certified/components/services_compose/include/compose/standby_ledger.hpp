// uses-cert: stamp-file GOLD 104C-7F5E-D3E1-C135
/// @file
/// Remembers whether the radio is in standby, for who may not ask the
/// selector without waiting.
#pragma once

#include <atomic>
#include <expected>
#include <mutex>

#include "svc/analog_cycle.hpp"
#include "svc/source_control.hpp"
#include "svc/standby_view.hpp"

namespace compose {

/// The standby every actor uses; it records what succeeded.
// uses-cert: stamp GOLD 9535-A1CF-3F9F-B0C6
class StandbyLedger final : public svc::IStandby,
                            public svc::IStandbyView {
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
    [[nodiscard]] bool held() const override;

private:
    svc::IStandby& standby_;
    const svc::IAnalogCycle& analog_;
    std::atomic<bool> held_{false};
    std::atomic<core::PowerEpoch> epoch_{core::PowerEpoch::first()};
    std::mutex order_;
};

}  // namespace compose
