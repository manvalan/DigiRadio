// uses-cert: stamp-file GOLD 9A53-8F8B-5889-1FA5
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
// uses-cert: stamp GOLD A98A-1C17-28EC-57C6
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
