// uses-cert: stamp-file GOLD 93F1-9913-B58B-9157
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
// uses-cert: stamp GOLD 6CBD-A67A-73C0-D746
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
// uses-cert: stamp GOLD FB30-ED2A-83B7-9220
svc::Alarm offAlarm()
{
    svc::AlarmSpec spec;
    spec.action = svc::AlarmAction::TurnOff;
    return *svc::Alarm::create(spec);
}

/// A schedule with that many alarms, FM, DAB and off in turn.
// uses-cert: stamp GOLD B60E-4667-2862-412C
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

// uses-cert: stamp GOLD 6D1A-D19E-8635-4B6B
TEST(AlarmScheduleCodec, WritesVersionCountRecordsAndChecksum)
{
    const auto bytes = AlarmScheduleCodec::encode(scheduleOf(2));
    ASSERT_EQ(bytes.size(), kTwoAlarmBytes);
    EXPECT_EQ(bytes[0], kWrittenVersion);
    EXPECT_EQ(bytes[1], 2);
    EXPECT_EQ(core::readU32Le(bytes, kNextIdAt), kThirdId);
    EXPECT_EQ(core::readU32Le(bytes, kFirstIdAt), 1U);
    EXPECT_EQ(core::readU32Le(bytes, kSecondIdAt), 2U);
    const std::size_t body = bytes.size() - kChecksumBytes;
    EXPECT_EQ(core::readU32Le(bytes, body),
              core::crc32(std::span(bytes).first(body)));
}

/// The bytes with their CRC-32 written again.
// uses-cert: stamp GOLD 9802-CE96-B70C-CD5F
std::vector<std::uint8_t> resealed(std::vector<std::uint8_t> bytes)
{
    bytes.resize(bytes.size() - kChecksumBytes);
    core::appendU32Le(bytes, core::crc32(bytes));
    return bytes;
}

/// Why the bytes are refused, or nothing when they are read.
// uses-cert: stamp GOLD B457-D8B9-0E03-041F
std::optional<svc::AlarmBlobError> refusal(
    const std::vector<std::uint8_t>& bytes)
{
    const auto schedule = AlarmScheduleCodec::decode(bytes);
    return schedule ? std::nullopt : std::optional(schedule.error());
}

/// The bytes of two alarms with one byte changed and the CRC-32 right.
// uses-cert: stamp GOLD EA1F-4C20-9378-A9F5
std::vector<std::uint8_t> changed(std::size_t offset, std::uint8_t value)
{
    auto bytes = AlarmScheduleCodec::encode(scheduleOf(2));
    bytes[offset] = value;
    return resealed(bytes);
}

// uses-cert: stamp GOLD 07B1-8F3F-DCE2-FDCD
TEST(AlarmScheduleCodec, ReadsBackNoneOneAndEightAlarms)
{
    for (const std::size_t count : {std::size_t{0}, std::size_t{1},
                                    kCapacity}) {
        const auto bytes = AlarmScheduleCodec::encode(scheduleOf(count));
        const auto read = AlarmScheduleCodec::decode(bytes);
        ASSERT_TRUE(read);
        EXPECT_EQ(read->entries().size(), count);
        EXPECT_EQ(AlarmScheduleCodec::encode(*read), bytes);
    }
}

// uses-cert: stamp GOLD 2525-C8A3-B9D6-3E86
TEST(AlarmScheduleCodec, ReadsBackEveryValue)
{
    const auto read = AlarmScheduleCodec::decode(
        AlarmScheduleCodec::encode(scheduleOf(2)));
    ASSERT_TRUE(read);
    const svc::AlarmSpec& spec = read->entries().back().alarm.spec();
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

// uses-cert: stamp GOLD 6E86-B79F-1168-64A8
TEST(AlarmScheduleCodec, RefusesAnotherVersion)
{
    EXPECT_EQ(refusal(changed(0, kFutureVersion)),
              svc::AlarmBlobError::UnknownVersion);
}

// uses-cert: stamp GOLD A064-152A-0ED3-F77B
TEST(AlarmScheduleCodec, RefusesBytesThatAreNotAWholeBlob)
{
    auto bytes = AlarmScheduleCodec::encode(scheduleOf(2));
    bytes.pop_back();
    EXPECT_EQ(refusal(bytes), svc::AlarmBlobError::Corrupt);
    EXPECT_EQ(refusal({}), svc::AlarmBlobError::Corrupt);
    EXPECT_EQ(refusal({kOldVersion}), svc::AlarmBlobError::Corrupt);
    EXPECT_EQ(refusal({kWrittenVersion}), svc::AlarmBlobError::Corrupt);
}

// uses-cert: stamp GOLD 79C2-7B40-57AC-D13A
TEST(AlarmScheduleCodec, RefusesAWrongChecksum)
{
    auto bytes = AlarmScheduleCodec::encode(scheduleOf(2));
    bytes.back() ^= 1;
    EXPECT_EQ(refusal(bytes), svc::AlarmBlobError::Corrupt);
}

// uses-cert: stamp GOLD BEC6-EE24-456E-5064
TEST(AlarmScheduleCodec, RefusesNineAlarms)
{
    auto bytes = AlarmScheduleCodec::encode(scheduleOf(kCapacity));
    const std::vector<std::uint8_t> record(
        bytes.begin() + kHeaderBytes,
        bytes.begin() + kHeaderBytes + kRecordBytes);
    bytes.insert(bytes.begin() + kHeaderBytes, record.begin(), record.end());
    bytes[1] = kCapacity + 1;
    EXPECT_EQ(refusal(resealed(bytes)), svc::AlarmBlobError::Corrupt);
}

// uses-cert: stamp GOLD F8F9-A5D8-56FA-382B
TEST(AlarmScheduleCodec, RefusesAnUnknownFlag)
{
    for (const std::size_t offset :
         {kActionAt, kStateAt, kHasStationAt, kSidFlagAt}) {
        EXPECT_EQ(refusal(changed(offset, 2)), svc::AlarmBlobError::Corrupt)
            << offset;
    }
}

// uses-cert: stamp GOLD 4055-AE1F-435B-9018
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
// uses-cert: stamp GOLD D001-8B3A-438E-A72C
AlarmSchedule scheduleAt(core::Level<core::ddB> volume)
{
    svc::AlarmSpec spec = radioAlarm(svc::TuneTarget{kFmKhz}).spec();
    spec.sound.volume = *core::VolumeLevel::make(volume);
    AlarmSchedule schedule;
    EXPECT_TRUE(schedule.add(*svc::Alarm::create(spec)));
    return schedule;
}

/// The volume of the first alarm held by the bytes, or nothing.
// uses-cert: stamp GOLD 8915-ED26-A9B7-EFF3
std::optional<core::Level<core::ddB>> volumeIn(
    const std::vector<std::uint8_t>& bytes)
{
    const auto read = AlarmScheduleCodec::decode(bytes);
    if (!read || read->entries().empty()) {
        return std::nullopt;
    }
    return read->entries().front().alarm.spec().sound.volume.value();
}

// uses-cert: stamp GOLD C45E-AB04-5C67-F62D
TEST(AlarmScheduleCodec, ReadsBackTenthsAndTheLoudestVolume)
{
    for (const auto volume : {kTenthsVolume, kLoudestVolume}) {
        EXPECT_EQ(volumeIn(AlarmScheduleCodec::encode(scheduleAt(volume))),
                  volume);
    }
}

// uses-cert: stamp GOLD 29C6-50E3-E651-D5CC
TEST(AlarmScheduleCodec, RefusesAStoredVolumeAboveTheRange)
{
    auto bytes = AlarmScheduleCodec::encode(scheduleAt(kLoudestVolume));
    ++bytes[kVolumeAt];
    EXPECT_EQ(refusal(resealed(bytes)), svc::AlarmBlobError::Corrupt);
}

/// The blob of version 1 kept in the constants.
// uses-cert: stamp GOLD A0A1-3B39-56B7-E1B3
std::vector<std::uint8_t> firstVersion()
{
    return {kFirstVersionBlob.begin(), kFirstVersionBlob.end()};
}

// uses-cert: stamp GOLD E747-B9CD-B385-9FE9
TEST(AlarmScheduleCodec, ReadsTheFirstVersionAndWritesTheCurrentOne)
{
    const auto read = AlarmScheduleCodec::decode(firstVersion());
    ASSERT_TRUE(read);
    ASSERT_EQ(read->entries().size(), 1U);
    const svc::AlarmSpec& spec = read->entries().front().alarm.spec();
    EXPECT_EQ(spec.sound.volume.value(), kFirstVersionVolume);
    EXPECT_EQ(spec.sound.duration.value(), kFirstVersionDuration);
    EXPECT_EQ(spec.sound.fadeIn.value(), kFirstVersionFade);
    EXPECT_EQ(read->entries().front().id, svc::AlarmId::fixed(1));
    EXPECT_EQ(read->nextId(), svc::AlarmId::fixed(2));
    EXPECT_EQ(AlarmScheduleCodec::encode(*read)[0], kWrittenVersion);
}

// uses-cert: stamp GOLD 22AD-110C-8ED1-13AA
TEST(AlarmScheduleCodec, RefusesADamagedBlobOfTheFirstVersion)
{
    auto flipped = firstVersion();
    flipped.back() ^= 1;
    auto shorter = firstVersion();
    shorter.pop_back();
    EXPECT_EQ(refusal(flipped), svc::AlarmBlobError::Corrupt);
    EXPECT_EQ(refusal(shorter), svc::AlarmBlobError::Corrupt);
}

/// The blob of version 2 kept in the constants.
// uses-cert: stamp GOLD C56A-47FF-ADE8-7D45
std::vector<std::uint8_t> secondVersion()
{
    return {kSecondVersionBlob.begin(), kSecondVersionBlob.end()};
}

// uses-cert: stamp GOLD 96D7-8CC6-7F9E-8786
TEST(AlarmScheduleCodec, ReadsTheSecondVersionAndGivesIdentities)
{
    const auto read = AlarmScheduleCodec::decode(secondVersion());
    ASSERT_TRUE(read);
    ASSERT_EQ(read->entries().size(), 1U);
    EXPECT_EQ(read->entries().front().id, svc::AlarmId::fixed(1));
    EXPECT_EQ(read->nextId(), svc::AlarmId::fixed(2));
    EXPECT_EQ(read->entries().front().alarm.spec().sound.volume.value(),
              kTenthsVolume);
}

// uses-cert: stamp GOLD E160-0AC1-24A0-F321
TEST(AlarmScheduleCodec, RefusesADamagedBlobOfTheSecondVersion)
{
    auto flipped = secondVersion();
    flipped.back() ^= 1;
    auto shorter = secondVersion();
    shorter.pop_back();
    EXPECT_EQ(refusal(flipped), svc::AlarmBlobError::Corrupt);
    EXPECT_EQ(refusal(shorter), svc::AlarmBlobError::Corrupt);
}

// uses-cert: stamp GOLD 0A10-EF4C-77B6-3BAB
TEST(AlarmScheduleCodec, KeepsIdentitiesAndTheNextOne)
{
    AlarmSchedule schedule = scheduleOf(kFourthId);
    ASSERT_TRUE(schedule.remove(svc::AlarmId::fixed(2)));
    ASSERT_TRUE(schedule.remove(svc::AlarmId::fixed(kFourthId)));
    const auto read =
        AlarmScheduleCodec::decode(AlarmScheduleCodec::encode(schedule));
    ASSERT_TRUE(read);
    EXPECT_EQ(read->entries().back().id, svc::AlarmId::fixed(kThirdId));
    EXPECT_EQ(read->nextId(), schedule.nextId());
}

// uses-cert: stamp GOLD 0157-7313-C4EF-E610
TEST(AlarmScheduleCodec, RefusesWrongIdentities)
{
    EXPECT_EQ(refusal(changed(kSecondIdAt, 1)),
              svc::AlarmBlobError::Corrupt);
    EXPECT_EQ(refusal(changed(kFirstIdAt, 0)), svc::AlarmBlobError::Corrupt);
    EXPECT_EQ(refusal(changed(kNextIdAt, 2)), svc::AlarmBlobError::Corrupt);
    EXPECT_EQ(refusal(changed(kNextIdAt, 1)), svc::AlarmBlobError::Corrupt);
}

// uses-cert: stamp GOLD 34F2-BEAB-B096-BC6B
TEST(AlarmScheduleCodec, RefusesAnEmptyTableWithoutANextIdentity)
{
    auto bytes = AlarmScheduleCodec::encode(AlarmSchedule{});
    bytes[kNextIdAt] = 0;
    EXPECT_EQ(refusal(resealed(bytes)), svc::AlarmBlobError::Corrupt);
}

}  // namespace
