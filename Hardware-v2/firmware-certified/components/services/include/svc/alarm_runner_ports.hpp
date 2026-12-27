// uses-cert: stamp-file GOLD 5CBD-ED9A-73E5-C2F8
/// @file
/// The ports of the alarm runner that the wake sequence does not need: the
/// local clock it reads and the control the rest of the radio has on it.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "svc/alarm_journal.hpp"
#include "svc/alarm_local_time.hpp"
#include "svc/alarm_schedule.hpp"
#include "svc/alarm_store_port.hpp"
#include "svc/clock_view.hpp"

namespace svc {

/// The date and time of the local calendar.
// uses-cert: stamp GOLD F0F7-0BFD-3EA9-971D
class ILocalClock {
public:
    /// Lets the concrete clock release its resources.
    virtual ~ILocalClock() = default;

    /// The local time now, or NotSynced.
    [[nodiscard]] virtual std::expected<LocalStamp, ClockError> now()
        const = 0;
};

/// Where the alarm under way is.
enum class AlarmPhase : std::uint8_t {
    Idle,
    WaitingSupply,
    Starting,
    Ramping,
    Playing,
};

/// What the alarms are doing, as of the last round.
// uses-cert: stamp GOLD 511C-0504-AAAB-E71C
struct AlarmStatus {
    AlarmPhase phase{AlarmPhase::Idle};
    /// The alarm that fires next; none without a time or an enabled alarm.
    std::optional<AlarmEntry> next{};
    /// The last firing written in the journal.
    std::optional<JournalEntry> last{};
    AlarmStoreCondition store{AlarmStoreCondition::NotLoaded};
    /// NotSynced or Synced: the local clock tells no more than that.
    ClockState clock{ClockState::NotSynced};
};

/// What any task may ask of the alarms.
// uses-cert: stamp GOLD F2B7-3E8E-E735-5B01
class IAlarmControl {
public:
    /// Lets the concrete control release its resources.
    virtual ~IAlarmControl() = default;

    /// A person commanded the sound: the alarm under way asks no more.
    /// With none under way, nothing is left pending.
    virtual void userTookOver() noexcept = 0;

    /// Stops the alarm under way and closes it.
    virtual void stop() noexcept = 0;

    /// What the alarms were doing at the last round.
    [[nodiscard]] virtual AlarmStatus status() const = 0;

    /// Whether an alarm was waking or ringing at the last round.
    [[nodiscard]] virtual bool underWay() const = 0;
};

}  // namespace svc
