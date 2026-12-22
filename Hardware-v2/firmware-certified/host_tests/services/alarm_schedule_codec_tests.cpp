// uses-cert: stamp-file GOLD 6E19-D30A-B169-771A
/// @file
/// Tests of the stored form of the alarms.
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "typed_values.hpp"
#include "alarm_test_constants.hpp"
#include "core/crc32.hpp"
#include "core/little_endian.hpp"
#include "svc/alarm_schedule_codec.hpp"

namespace {

using svc_test::channelOf;

using namespace alarm_test;
using svc::AlarmSchedule;
using svc::AlarmScheduleCodec;

/// An alarm with no value left at its default.
// uses-cert: stamp GOLD EE1E-BBF3-B2E6-25D5
svc::Alarm radioAlarm(svc::TuneTarget station)
{
    svc::AlarmSpec spec;
    spec.state = svc::AlarmState::Disabled;
    spec.time =
        *svc::AlarmTime::make(kLastHour, kLastMinute, kMondayAndSunday);
    spec.station = station;
    spec.sound = *svc::AlarmSound::make(kLowestVolume, kLongestMinutes,
                                       kLongestFadeSeconds);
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

// uses-cert: stamp GOLD 55AA-B6ED-0E2D-04D7
TEST(AlarmScheduleCodec, WritesVersionCountRecordsAndChecksum)
{
    const auto bytes = AlarmScheduleCodec::encode(scheduleOf(2));
    ASSERT_EQ(bytes.size(), kTwoAlarmBytes);
    EXPECT_EQ(bytes[0], kWrittenVersion);
    EXPECT_EQ(bytes[1], 2);
    const std::size_t body = bytes.size() - kChecksumBytes;
    EXPECT_EQ(core::readU32Le(bytes, body),
              core::crc32(std::span(bytes).first(body)));
}

/// The bytes with their CRC-32 written again.
// uses-cert: stamp GOLD 3F7A-F43B-EBB9-6BAE
std::vector<std::uint8_t> resealed(std::vector<std::uint8_t> bytes)
{
    bytes.resize(bytes.size() - kChecksumBytes);
    core::appendU32Le(bytes, core::crc32(bytes));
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

// uses-cert: stamp GOLD 2E1E-33FF-156D-C7DA
TEST(AlarmScheduleCodec, ReadsBackEveryValue)
{
    const auto read = AlarmScheduleCodec::decode(
        AlarmScheduleCodec::encode(scheduleOf(2)));
    ASSERT_TRUE(read);
    const svc::AlarmSpec& spec = read->alarms().back().spec();
    EXPECT_EQ(spec.state, svc::AlarmState::Disabled);
    EXPECT_EQ(spec.time.days.value(), kMondayAndSunday);
    EXPECT_EQ(spec.station,
              (svc::TuneTarget{
                  svc::DabTarget{channelOf(kDabIndex), kServiceId}}));
    EXPECT_EQ(spec.sound.volume.value(),
              kLowestVolume);
    EXPECT_EQ(spec.sound.duration.value(), kLongestMinutes);
    EXPECT_EQ(spec.sound.fadeIn.value(), kLongestFadeSeconds);
}

// uses-cert: stamp GOLD 8CAE-FEE0-6CFD-35D5
TEST(AlarmScheduleCodec, RefusesAnotherVersion)
{
    EXPECT_EQ(refusal(changed(0, kFutureVersion)),
              svc::AlarmBlobError::UnknownVersion);
}

// uses-cert: stamp GOLD B69B-2253-19CA-2C2F
TEST(AlarmScheduleCodec, RefusesBytesThatAreNotAWholeBlob)
{
    auto bytes = AlarmScheduleCodec::encode(scheduleOf(2));
    bytes.pop_back();
    EXPECT_EQ(refusal(bytes), svc::AlarmBlobError::Corrupt);
    EXPECT_EQ(refusal({}), svc::AlarmBlobError::Corrupt);
    EXPECT_EQ(refusal({kOldVersion}), svc::AlarmBlobError::Corrupt);
    EXPECT_EQ(refusal({kWrittenVersion}), svc::AlarmBlobError::Corrupt);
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

/// One alarm with that volume.
// uses-cert: stamp GOLD 0B17-5A6F-F048-1966
AlarmSchedule scheduleAt(core::Level<core::ddB> volume)
{
    svc::AlarmSpec spec = radioAlarm(svc::TuneTarget{kFmKhz}).spec();
    spec.sound.volume = *core::VolumeLevel::make(volume);
    AlarmSchedule schedule;
    EXPECT_TRUE(schedule.add(*svc::Alarm::create(spec)));
    return schedule;
}

/// The volume of the first alarm held by the bytes, or nothing.
// uses-cert: stamp GOLD BC25-8DFB-7061-C5C5
std::optional<core::Level<core::ddB>> volumeIn(
    const std::vector<std::uint8_t>& bytes)
{
    const auto read = AlarmScheduleCodec::decode(bytes);
    if (!read || read->alarms().empty()) {
        return std::nullopt;
    }
    return read->alarms().front().spec().sound.volume.value();
}

// uses-cert: stamp GOLD CBBF-5FF6-AA4B-A9AE
TEST(AlarmScheduleCodec, ReadsBackTenthsAndTheLoudestVolume)
{
    for (const auto volume : {kTenthsVolume, kLoudestVolume}) {
        EXPECT_EQ(volumeIn(AlarmScheduleCodec::encode(scheduleAt(volume))),
                  volume);
    }
}

// uses-cert: stamp GOLD 9438-EFEE-CD85-8B17
TEST(AlarmScheduleCodec, RefusesAStoredVolumeAboveTheRange)
{
    auto bytes = AlarmScheduleCodec::encode(scheduleAt(kLoudestVolume));
    ++bytes[kVolumeAt];
    EXPECT_EQ(refusal(resealed(bytes)), svc::AlarmBlobError::Corrupt);
}

/// The blob of version 1 kept in the constants.
// uses-cert: stamp GOLD FC5B-D3D5-F9DC-BF4B
std::vector<std::uint8_t> firstVersion()
{
    return {kFirstVersionBlob.begin(), kFirstVersionBlob.end()};
}

// uses-cert: stamp GOLD 8588-A066-DE99-1ECA
TEST(AlarmScheduleCodec, ReadsTheFirstVersionAndWritesTheSecond)
{
    const auto read = AlarmScheduleCodec::decode(firstVersion());
    ASSERT_TRUE(read);
    ASSERT_EQ(read->alarms().size(), 1U);
    const svc::AlarmSpec& spec = read->alarms().front().spec();
    EXPECT_EQ(spec.sound.volume.value(), kFirstVersionVolume);
    EXPECT_EQ(spec.sound.duration.value(), kFirstVersionDuration);
    EXPECT_EQ(spec.sound.fadeIn.value(), kFirstVersionFade);
    EXPECT_EQ(AlarmScheduleCodec::encode(*read)[0], kWrittenVersion);
}

// uses-cert: stamp GOLD B32B-9D46-4C4C-DB2F
TEST(AlarmScheduleCodec, RefusesADamagedBlobOfTheFirstVersion)
{
    auto flipped = firstVersion();
    flipped.back() ^= 1;
    auto shorter = firstVersion();
    shorter.pop_back();
    EXPECT_EQ(refusal(flipped), svc::AlarmBlobError::Corrupt);
    EXPECT_EQ(refusal(shorter), svc::AlarmBlobError::Corrupt);
}

}  // namespace
