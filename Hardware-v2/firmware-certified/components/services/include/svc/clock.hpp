// uses-cert: stamp-file GOLD C984-3561-9DBF-184A
/// @file
/// The time of the device, extrapolated from the best sample received.
#pragma once

#include <mutex>
#include <optional>

#include "svc/clock_view.hpp"
#include "svc/time_ports.hpp"

namespace svc {

/// Keeps one sample and adds to it the monotonic time gone by since. Every
/// method may be called from any task.
// uses-cert: stamp GOLD 6911-D910-46C2-F689
class Clock final : public ITimeSink, public IClockView {
public:
    [[nodiscard]] std::expected<void, SyncRefusal> offer(
        const TimeSample& sample) override;

    [[nodiscard]] std::expected<LocalTime, ClockError> now(
        core::Instant<core::ms> at) const override;

    [[nodiscard]] std::expected<UtcTime, ClockError> utc(
        core::Instant<core::ms> at) const override;

    [[nodiscard]] ClockStatus status(
        core::Instant<core::ms> at) const override;

private:
    /// A copy of the sample in use.
    [[nodiscard]] std::optional<TimeSample> current() const;

    mutable std::mutex mutex_;
    std::optional<TimeSample> sample_;
};

}  // namespace svc
