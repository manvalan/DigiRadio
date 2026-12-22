// uses-cert: stamp-file GOLD BD83-FFE4-9343-99FF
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

#include "svc/tune_target_codec.hpp"

namespace svc {

namespace {

/// Appends the volume, the duration and the fade-in of the record.
// uses-cert: stamp GOLD 516E-E3AF-E549-2EEF
void appendSound(std::vector<std::uint8_t>& out, const AlarmSound& sound)
{
    const auto volume = core::truncateTo<core::dB>(sound.volume.value());
    out.push_back(static_cast<std::uint8_t>(volume.value()));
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

/// Checks that the count is possible and the length is the one it implies.
// uses-cert: stamp GOLD 2E3F-F83A-5DE8-C572
std::expected<void, AlarmBlobError> checkLength(
    std::span<const std::uint8_t> bytes)
{
    constexpr std::size_t kEnvelope = kAlarmBlobHeaderBytes + kWordBytes;
    if (bytes.size() < kEnvelope) {
        return std::unexpected(AlarmBlobError::Corrupt);
    }
    const std::size_t count = bytes[kAlarmBlobCountOffset];
    if (count > kMaxAlarms ||
        bytes.size() != kEnvelope + count * kAlarmRecordBytes) {
        return std::unexpected(AlarmBlobError::Corrupt);
    }
    return {};
}

/// Checks the version first, then the length and the CRC-32.
// uses-cert: stamp GOLD B36A-9903-4917-6ED1
std::expected<void, AlarmBlobError> checkFrame(
    std::span<const std::uint8_t> bytes)
{
    if (!bytes.empty() &&
        bytes[kAlarmBlobVersionOffset] != kAlarmBlobVersion) {
        return std::unexpected(AlarmBlobError::UnknownVersion);
    }
    if (const auto length = checkLength(bytes); !length) {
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
// uses-cert: stamp GOLD 1C38-859C-3A1A-F4D0
std::expected<AlarmSound, AlarmError> soundAt(
    std::span<const std::uint8_t> record)
{
    return AlarmSound::make(
        core::Level<core::dB>{
            static_cast<std::int8_t>(record[kAlarmVolumeOffset])},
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

/// All the records of a checked frame, or Corrupt: never part of them.
// uses-cert: stamp GOLD 26A7-5556-705C-B648
std::expected<AlarmSchedule, AlarmBlobError> readRecords(
    std::span<const std::uint8_t> bytes)
{
    AlarmSchedule schedule;
    const std::size_t count = bytes[kAlarmBlobCountOffset];
    for (std::size_t index = 0; index < count; ++index) {
        const auto alarm = alarmAt(bytes.subspan(
            kAlarmBlobHeaderBytes + index * kAlarmRecordBytes,
            kAlarmRecordBytes));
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
