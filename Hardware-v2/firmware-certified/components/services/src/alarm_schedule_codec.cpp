// uses-cert: stamp-file GOLD 4BF0-7666-E6BE-FA30
/// @file
/// Byte layout of the stored alarms.

#include "core/crc32.hpp"
#include "core/little_endian.hpp"
#include "svc/alarm_schedule_codec.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <vector>

#include "svc/stored_volume.hpp"
#include "svc/tune_target_codec.hpp"

namespace svc {

namespace {

/// Appends the volume, the duration and the fade-in of the record.
// uses-cert: stamp GOLD 3774-7314-6A2A-109A
void appendSound(std::vector<std::uint8_t>& out, const AlarmSound& sound)
{
    appendVolume(out, sound.volume);
    core::appendU32Le(out, static_cast<std::uint32_t>(
                               sound.duration.value().value()));
    core::appendU32Le(out, static_cast<std::uint32_t>(
                               sound.fadeIn.value().value()));
}

/// Appends the fixed-length record of the alarm.
// uses-cert: stamp GOLD A73F-2894-D674-07DA
void appendRecord(std::vector<std::uint8_t>& out, const AlarmSpec& spec)
{
    for (const int field :
         {static_cast<int>(spec.action), static_cast<int>(spec.state),
          spec.time.hour.value(), spec.time.minute.value(),
          spec.time.days.value(),
          static_cast<int>(spec.station.has_value())}) {
        out.push_back(static_cast<std::uint8_t>(field));
    }
    if (spec.station) {
        TuneTargetCodec::append(out, *spec.station);
    } else {
        TuneTargetCodec::appendAbsent(out);
    }
    appendSound(out, spec.sound);
}

/// Bytes of one record of that version, or nothing for an unknown one.
// uses-cert: stamp GOLD DD2B-EDDE-8114-0FA6
std::optional<std::size_t> recordBytesOf(std::uint8_t version)
{
    if (version == kAlarmBlobVersion) {
        return kAlarmRecordBytes;
    }
    if (version == kAlarmFirstBlobVersion) {
        return kAlarmFirstRecordBytes;
    }
    return std::nullopt;
}

/// Checks that the count is possible and the length is the one it implies.
// uses-cert: stamp GOLD B8FA-AE44-D799-3F2C
std::expected<void, AlarmBlobError> checkLength(
    std::span<const std::uint8_t> bytes, std::size_t recordBytes)
{
    constexpr std::size_t kEnvelope = kAlarmBlobHeaderBytes + kWordBytes;
    if (bytes.size() < kEnvelope) {
        return std::unexpected(AlarmBlobError::Corrupt);
    }
    const std::size_t count = bytes[kAlarmBlobCountOffset];
    if (count > kMaxAlarms ||
        bytes.size() != kEnvelope + count * recordBytes) {
        return std::unexpected(AlarmBlobError::Corrupt);
    }
    return {};
}

/// Checks the version first, then the length and the CRC-32.
// uses-cert: stamp GOLD 94CA-5FEE-64D0-D3B3
std::expected<void, AlarmBlobError> checkFrame(
    std::span<const std::uint8_t> bytes)
{
    if (bytes.empty()) {
        return std::unexpected(AlarmBlobError::Corrupt);
    }
    const auto recordBytes = recordBytesOf(bytes[kAlarmBlobVersionOffset]);
    if (!recordBytes) {
        return std::unexpected(AlarmBlobError::UnknownVersion);
    }
    if (const auto length = checkLength(bytes, *recordBytes); !length) {
        return length;
    }
    const std::size_t body = bytes.size() - kWordBytes;
    if (core::crc32(bytes.first(body)) != core::readU32Le(bytes, body)) {
        return std::unexpected(AlarmBlobError::Corrupt);
    }
    return {};
}

/// The stored bytes of the station of the record.
// uses-cert: stamp GOLD 46C0-CA8E-B16B-B718
std::span<const std::uint8_t> targetBytes(
    std::span<const std::uint8_t> record)
{
    return record.subspan(kAlarmTargetOffset, kTuneTargetBytes);
}

/// Whether the action, the state and the flags are values that encode
/// writes.
// uses-cert: stamp GOLD D9B9-59C6-075E-3DA5
bool hasKnownFields(std::span<const std::uint8_t> record)
{
    return record[kAlarmActionOffset] <=
               static_cast<std::uint8_t>(AlarmAction::TurnOff) &&
           record[kAlarmStateOffset] <=
               static_cast<std::uint8_t>(AlarmState::Disabled) &&
           record[kAlarmHasStationOffset] <= 1 &&
           TuneTargetCodec::hasKnownFields(targetBytes(record));
}

/// The station of the record, none, or Corrupt when it cannot be tuned.
// uses-cert: stamp GOLD 8E1A-41B9-6FBB-2014
std::expected<std::optional<TuneTarget>, AlarmBlobError> stationAt(
    std::span<const std::uint8_t> record)
{
    if (record[kAlarmHasStationOffset] == 0) {
        return std::nullopt;
    }
    const auto target = TuneTargetCodec::read(targetBytes(record));
    if (!target) {
        return std::unexpected(AlarmBlobError::Corrupt);
    }
    return *target;
}

/// The sound of the record, or the first value outside its limits.
// uses-cert: stamp GOLD 2C9F-D2F9-AFC5-FAAF
std::expected<AlarmSound, AlarmError> soundAt(
    std::span<const std::uint8_t> record)
{
    const auto volume = readVolume(record, kAlarmVolumeOffset);
    if (!volume) {
        return std::unexpected(AlarmError::BadVolume);
    }
    return AlarmSound::make(
        volume->value(),
        core::Delay<minute>{core::readU32Le(record, kAlarmDurationOffset)},
        core::Delay<core::s>{core::readU32Le(record, kAlarmFadeInOffset)});
}

/// The alarm of the record, through the checks of Alarm::create.
// uses-cert: stamp GOLD B89C-FE43-5CC9-6E3D
std::expected<Alarm, AlarmBlobError> alarmAt(
    std::span<const std::uint8_t> record)
{
    const auto station = stationAt(record);
    const auto time = AlarmTime::make(record[kAlarmHourOffset],
                                      record[kAlarmMinuteOffset],
                                      record[kAlarmDaysOffset]);
    const auto sound = soundAt(record);
    if (!hasKnownFields(record) || !station || !time || !sound) {
        return std::unexpected(AlarmBlobError::Corrupt);
    }
    const auto alarm = Alarm::create(
        {static_cast<AlarmAction>(record[kAlarmActionOffset]),
         static_cast<AlarmState>(record[kAlarmStateOffset]), *time, *station,
         *sound});
    if (!alarm) {
        return std::unexpected(AlarmBlobError::Corrupt);
    }
    return *alarm;
}

/// The record at index of a checked frame, in the current layout.
// uses-cert: stamp GOLD 09BE-4CE1-79E0-3DC1
std::vector<std::uint8_t> currentRecord(std::span<const std::uint8_t> bytes,
                                        std::size_t index)
{
    const std::uint8_t version = bytes[kAlarmBlobVersionOffset];
    const std::size_t size = *recordBytesOf(version);
    const auto stored =
        bytes.subspan(kAlarmBlobHeaderBytes + index * size, size);
    if (version == kAlarmFirstBlobVersion) {
        return withWideVolume(stored, kAlarmVolumeOffset);
    }
    return {stored.begin(), stored.end()};
}

/// All the records of a checked frame, or Corrupt: never part of them.
// uses-cert: stamp GOLD 0ABA-EADF-F7AE-6B91
std::expected<AlarmSchedule, AlarmBlobError> readRecords(
    std::span<const std::uint8_t> bytes)
{
    AlarmSchedule schedule;
    const std::size_t count = bytes[kAlarmBlobCountOffset];
    for (std::size_t index = 0; index < count; ++index) {
        const auto alarm = alarmAt(currentRecord(bytes, index));
        if (!alarm || !schedule.add(*alarm)) {
            return std::unexpected(AlarmBlobError::Corrupt);
        }
    }
    return schedule;
}

}  // namespace

// uses-cert: stamp GOLD 0F63-B594-2ACC-AE99
std::vector<std::uint8_t> AlarmScheduleCodec::encode(
    const AlarmSchedule& schedule)
{
    std::vector<std::uint8_t> bytes{
        kAlarmBlobVersion,
        static_cast<std::uint8_t>(schedule.entries().size())};
    for (const AlarmEntry& entry : schedule.entries()) {
        appendRecord(bytes, entry.alarm.spec());
    }
    core::appendU32Le(bytes, core::crc32(bytes));
    return bytes;
}

// uses-cert: stamp GOLD 40C1-A6CC-578D-0E6F
std::expected<AlarmSchedule, AlarmBlobError> AlarmScheduleCodec::decode(
    std::span<const std::uint8_t> bytes)
{
    return checkFrame(bytes).and_then(
        [bytes] { return readRecords(bytes); });
}

}  // namespace svc
