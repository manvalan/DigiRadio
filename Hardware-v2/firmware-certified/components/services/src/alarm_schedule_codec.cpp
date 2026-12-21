// uses-cert: stamp-file GOLD 4F60-955D-4426-B8CA
/// @file
/// Byte layout of the stored alarms.

#include "svc/alarm_schedule_codec.hpp"

#include <cstdint>
#include <vector>

#include "ble_maint/crc32.hpp"
#include "svc/little_endian.hpp"
#include "svc/tune_target_codec.hpp"

namespace svc {

namespace {

/// Appends the fixed-length record of the alarm.
// uses-cert: stamp GOLD ACF1-4646-897D-E143
void appendRecord(std::vector<std::uint8_t>& out, const AlarmSpec& spec)
{
    for (const int field :
         {static_cast<int>(spec.action), static_cast<int>(spec.state),
          spec.time.hour, spec.time.minute, spec.time.daysMask,
          static_cast<int>(spec.station.has_value())}) {
        out.push_back(static_cast<std::uint8_t>(field));
    }
    TuneTargetCodec::append(out, spec.station.value_or(TuneTarget{}));
    out.push_back(static_cast<std::uint8_t>(spec.sound.volumeDb));
    appendWord(out,
               static_cast<std::uint32_t>(spec.sound.durationMinutes));
    appendWord(out, static_cast<std::uint32_t>(spec.sound.fadeInSeconds));
}

}  // namespace

// uses-cert: stamp GOLD 4926-14F0-EB14-BCEB
std::vector<std::uint8_t> AlarmScheduleCodec::encode(
    const AlarmSchedule& schedule)
{
    std::vector<std::uint8_t> bytes{
        kAlarmBlobVersion,
        static_cast<std::uint8_t>(schedule.alarms().size())};
    for (const Alarm& alarm : schedule.alarms()) {
        appendRecord(bytes, alarm.spec());
    }
    appendWord(bytes, ble_maint::crc32(bytes));
    return bytes;
}

}  // namespace svc
