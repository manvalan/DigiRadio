// uses-cert: stamp-file GOLD 8261-042C-7BB0-9132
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
// uses-cert: stamp GOLD AED5-B37B-0E85-28A5
void appendSound(std::vector<std::uint8_t>& out, const AlarmSound& sound)
{
    appendVolume(out, sound.volume);
    core::appendU32Le(out, static_cast<std::uint32_t>(
                               sound.duration.value().value()));
    core::appendU32Le(out, static_cast<std::uint32_t>(
                               sound.fadeIn.value().value()));
}

/// Appends the fixed-length record of the alarm.
// uses-cert: stamp GOLD BABC-BB56-CF8D-891B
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
// uses-cert: stamp GOLD FC4E-AB1C-18FB-1AE7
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
// uses-cert: stamp GOLD 2DFF-68B1-5064-165C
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
// uses-cert: stamp GOLD 722B-ADDD-B995-528F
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
// uses-cert: stamp GOLD 505C-51B1-536E-7F26
std::span<const std::uint8_t> targetBytes(
    std::span<const std::uint8_t> record)
{
    return record.subspan(kAlarmTargetOffset, kTuneTargetBytes);
}

/// Whether the action, the state and the flags are values that encode
/// writes.
// uses-cert: stamp GOLD 5E11-F49F-FEEB-A6F5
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
// uses-cert: stamp GOLD ED33-591B-2FDD-8C1E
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
// uses-cert: stamp GOLD 2508-FCDB-9549-FC7C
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
// uses-cert: stamp GOLD 5B55-EA04-854F-2E7D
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
// uses-cert: stamp GOLD ADC3-243D-AEEA-E962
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
// uses-cert: stamp GOLD DCCD-54D3-4D43-1C54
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

// uses-cert: stamp GOLD DB20-5EBD-F2DF-8178
std::vector<std::uint8_t> AlarmScheduleCodec::encode(
    const AlarmSchedule& schedule)
{
    std::vector<std::uint8_t> bytes{
        kAlarmBlobVersion,
        static_cast<std::uint8_t>(schedule.alarms().size())};
    for (const Alarm& alarm : schedule.alarms()) {
        appendRecord(bytes, alarm.spec());
    }
    core::appendU32Le(bytes, core::crc32(bytes));
    return bytes;
}

// uses-cert: stamp GOLD 2E18-1AF9-04F4-ACA3
std::expected<AlarmSchedule, AlarmBlobError> AlarmScheduleCodec::decode(
    std::span<const std::uint8_t> bytes)
{
    return checkFrame(bytes).and_then(
        [bytes] { return readRecords(bytes); });
}

}  // namespace svc
