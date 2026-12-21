// uses-cert: stamp-file GOLD 265E-8902-478D-C181
/// @file
/// Tests of the stored form of the alarms.
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "alarm_test_constants.hpp"
#include "ble_maint/crc32.hpp"
#include "svc/alarm_schedule_codec.hpp"
#include "svc/little_endian.hpp"

namespace {

using namespace alarm_test;
using svc::AlarmSchedule;
using svc::AlarmScheduleCodec;

/// An alarm with no value left at its default.
// uses-cert: stamp GOLD DDAE-7172-145D-20C0
svc::Alarm radioAlarm(svc::TuneTarget station)
{
    svc::AlarmSpec spec;
    spec.state = svc::AlarmState::Disabled;
    spec.time = {kLastHour, kLastMinute, kMondayAndSunday};
    spec.station = station;
    spec.sound = {kLowestVolumeDb, kLongestMinutes, kLongestFadeSeconds};
    return *svc::Alarm::create(spec);
}

/// An alarm with no station.
// uses-cert: stamp GOLD 3D2D-DD5E-B89C-DDE1
svc::Alarm offAlarm()
{
    svc::AlarmSpec spec;
    spec.action = svc::AlarmAction::TurnOff;
    return *svc::Alarm::create(spec);
}

/// A schedule with that many alarms, FM, DAB and off in turn.
// uses-cert: stamp GOLD F336-A2F2-AFF4-78D5
AlarmSchedule scheduleOf(std::size_t count)
{
    const std::vector<svc::Alarm> kinds{
        radioAlarm(svc::TuneTarget{kFmKhz}),
        radioAlarm(svc::DabTarget{kDabIndex, kServiceId}), offAlarm()};
    AlarmSchedule schedule;
    for (std::size_t index = 0; index < count; ++index) {
        EXPECT_TRUE(schedule.add(kinds[index % kinds.size()]));
    }
    return schedule;
}

// uses-cert: stamp GOLD ED69-57D4-A161-9D99
TEST(AlarmScheduleCodec, WritesVersionCountRecordsAndChecksum)
{
    const auto bytes = AlarmScheduleCodec::encode(scheduleOf(2));
    ASSERT_EQ(bytes.size(), kTwoAlarmBytes);
    EXPECT_EQ(bytes[0], 1);
    EXPECT_EQ(bytes[1], 2);
    const std::size_t body = bytes.size() - kChecksumBytes;
    EXPECT_EQ(svc::readWord(std::span(bytes).subspan(body)),
              ble_maint::crc32(std::span(bytes).first(body)));
}

}  // namespace
