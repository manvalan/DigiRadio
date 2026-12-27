// uses-cert: stamp-file GOLD 667B-D225-666D-53B3
/// @file
/// The alarms of the radio: clock, firing, wake and session.
#pragma once

#include <atomic>
#include <cstdint>
#include <expected>
#include <mutex>
#include <vector>

#include "core/point.hpp"
#include "svc/alarm_ringer.hpp"
#include "svc/alarm_runner_ports.hpp"
#include "svc/alarm_store_port.hpp"
#include "svc/alarm_trigger.hpp"
#include "svc/sleep_ports.hpp"

namespace svc {

/// Every port of the runner. All of them must outlive it.
// uses-cert: stamp GOLD B004-25E3-7694-ABE6
struct AlarmRunnerPorts {
    const ILocalClock& clock;
    IAlarmStore& store;
    ISleepControl& sleep;
    /// The journal among them.
    WakePorts wake;
};

/// Runs the alarms: one round serves the request of another task, then the
/// time, then what fires, then the alarm under way. tick() is for the
/// services loop only; the rest may be called from any task.
// uses-cert: stamp GOLD 7AEA-4BC4-396E-16C9
class AlarmRunner final : public IAlarmControl {
public:
    /// The ports must outlive this.
    explicit AlarmRunner(const AlarmRunnerPorts& ports) noexcept;

    /// One round.
    void tick(core::Instant<core::ms> now);

    void userTookOver() noexcept override;
    void stop() noexcept override;
    [[nodiscard]] AlarmStatus status() const override;
    [[nodiscard]] bool underWay() const override;

private:
    /// What another task asked since the last round.
    enum class Request : std::uint8_t { None, TookOver, Stop };

    void handleRequest(core::Instant<core::ms> now);

    /// What fires at this round; nothing without a time.
    [[nodiscard]] std::vector<DueAlarm> collectDue(
        const std::expected<LocalStamp, ClockError>& stamp);

    /// Serves the latest of them, the first in the table among equals.
    void launch(const std::vector<DueAlarm>& due,
                core::Instant<core::ms> now);

    /// Writes Superseded for every alarm of the round but the served one.
    void skipAllBut(const DueAlarm& served,
                    const std::vector<DueAlarm>& due);

    void publish(const std::expected<LocalStamp, ClockError>& stamp);

    AlarmRunnerPorts ports_;
    AlarmTrigger trigger_{};
    AlarmRinger ringer_;
    std::atomic<Request> request_{Request::None};
    mutable std::mutex mutex_;
    AlarmStatus status_{};
};

}  // namespace svc
