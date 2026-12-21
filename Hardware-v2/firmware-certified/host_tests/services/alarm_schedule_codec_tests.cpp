// uses-cert: stamp-file GOLD 7D5A-68ED-6496-D9DA
/// @file
/// Tests of the stored form of the alarms.
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "typed_values.hpp"
#include "alarm_test_constants.hpp"
#include "ble_maint/crc32.hpp"
#include "svc/alarm_schedule_codec.hpp"
#include "svc/little_endian.hpp"

namespace {

using svc_test::channelOf;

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
// uses-cert: stamp GOLD 95A9-B5F9-B921-09F2
AlarmSchedule scheduleOf(std::size_t count)
{
    const std::vector<svc::Alarm> kinds{
        radioAlarm(svc::TuneTarget{kFmKhz}),
        radioAlarm(svc::DabTarget{channelOf(kDabIndex), kServiceId}),
        offAlarm()};
    AlarmSchedule schedule;
    for (std::size_t index = 0; index < count; ++index) {
        EXPECT_TRUE(schedule.add(kinds[index % kinds.size()]));
    }
    return schedule;
}

// uses-cert: stamp GOLD AA1E-2F8C-ABF3-A38B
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

/// The bytes with their CRC-32 written again.
// uses-cert: stamp GOLD F5D9-A6EE-99F9-6EE9
std::vector<std::uint8_t> resealed(std::vector<std::uint8_t> bytes)
{
    bytes.resize(bytes.size() - kChecksumBytes);
    svc::appendWord(bytes, ble_maint::crc32(bytes));
    return bytes;
}

/// Why the bytes are refused, or nothing when they are read.
// uses-cert: stamp GOLD DB9F-644E-D413-0E55
std::optional<svc::AlarmBlobError> refusal(
    const std::vector<std::uint8_t>& bytes)
{
    const auto schedule = AlarmScheduleCodec::decode(bytes);
    return schedule ? std::nullopt : std::optional(schedule.error());
}

/// The bytes of two alarms with one byte changed and the CRC-32 right.
// uses-cert: stamp GOLD 9511-D421-CEAA-F7AE
std::vector<std::uint8_t> changed(std::size_t offset, std::uint8_t value)
{
    auto bytes = AlarmScheduleCodec::encode(scheduleOf(2));
    bytes[offset] = value;
    return resealed(bytes);
}

// uses-cert: stamp GOLD E2E1-9712-CB72-B92E
TEST(AlarmScheduleCodec, ReadsBackNoneOneAndEightAlarms)
{
    for (const std::size_t count : {std::size_t{0}, std::size_t{1},
                                    kCapacity}) {
        const auto bytes = AlarmScheduleCodec::encode(scheduleOf(count));
        const auto read = AlarmScheduleCodec::decode(bytes);
        ASSERT_TRUE(read);
        EXPECT_EQ(read->alarms().size(), count);
        EXPECT_EQ(AlarmScheduleCodec::encode(*read), bytes);
    }
}

// uses-cert: stamp GOLD 4761-9AC7-A58B-FA42
TEST(AlarmScheduleCodec, ReadsBackEveryValue)
{
    const auto read = AlarmScheduleCodec::decode(
        AlarmScheduleCodec::encode(scheduleOf(2)));
    ASSERT_TRUE(read);
    const svc::AlarmSpec& spec = read->alarms().back().spec();
    EXPECT_EQ(spec.state, svc::AlarmState::Disabled);
    EXPECT_EQ(spec.time.daysMask, kMondayAndSunday);
    EXPECT_EQ(spec.station,
              (svc::TuneTarget{
                  svc::DabTarget{channelOf(kDabIndex), kServiceId}}));
    EXPECT_EQ(spec.sound.volumeDb, kLowestVolumeDb);
    EXPECT_EQ(spec.sound.durationMinutes, kLongestMinutes);
    EXPECT_EQ(spec.sound.fadeInSeconds, kLongestFadeSeconds);
}

// uses-cert: stamp GOLD F2D0-2727-C53B-E6B0
TEST(AlarmScheduleCodec, RefusesAnotherVersion)
{
    EXPECT_EQ(refusal(changed(0, 2)), svc::AlarmBlobError::UnknownVersion);
}

// uses-cert: stamp GOLD C757-1488-19E7-3BAF
TEST(AlarmScheduleCodec, RefusesBytesThatAreNotAWholeBlob)
{
    auto bytes = AlarmScheduleCodec::encode(scheduleOf(2));
    bytes.pop_back();
    EXPECT_EQ(refusal(bytes), svc::AlarmBlobError::Corrupt);
    EXPECT_EQ(refusal({}), svc::AlarmBlobError::Corrupt);
    EXPECT_EQ(refusal({1}), svc::AlarmBlobError::Corrupt);
}

// uses-cert: stamp GOLD EFC5-06C8-51B9-C0E3
TEST(AlarmScheduleCodec, RefusesAWrongChecksum)
{
    auto bytes = AlarmScheduleCodec::encode(scheduleOf(2));
    bytes.back() ^= 1;
    EXPECT_EQ(refusal(bytes), svc::AlarmBlobError::Corrupt);
}

// uses-cert: stamp GOLD EFD3-51C0-4F69-8160
TEST(AlarmScheduleCodec, RefusesNineAlarms)
{
    auto bytes = AlarmScheduleCodec::encode(scheduleOf(kCapacity));
    const std::vector<std::uint8_t> record(
        bytes.begin() + 2, bytes.begin() + 2 + kRecordBytes);
    bytes.insert(bytes.begin() + 2, record.begin(), record.end());
    bytes[1] = kCapacity + 1;
    EXPECT_EQ(refusal(resealed(bytes)), svc::AlarmBlobError::Corrupt);
}

// uses-cert: stamp GOLD C46C-940C-14C7-7E42
TEST(AlarmScheduleCodec, RefusesAnUnknownFlag)
{
    for (const std::size_t offset :
         {kActionAt, kStateAt, kHasStationAt, kSidFlagAt}) {
        EXPECT_EQ(refusal(changed(offset, 2)), svc::AlarmBlobError::Corrupt)
            << offset;
    }
}

// uses-cert: stamp GOLD 782F-1854-3193-DD27
TEST(AlarmScheduleCodec, RefusesAWholeListForOneWrongRecord)
{
    for (const std::size_t offset : {kSecondHourAt, kSecondDaysAt}) {
        EXPECT_EQ(refusal(changed(offset, kDaysAboveRange)),
                  svc::AlarmBlobError::Corrupt)
            << offset;
    }
    EXPECT_EQ(refusal(changed(kSecondBandAt, 2)),
              svc::AlarmBlobError::Corrupt);
    EXPECT_EQ(refusal(changed(kSecondDabIndexAt, kDabIndexAboveRange)),
              svc::AlarmBlobError::Corrupt);
}

}  // namespace
