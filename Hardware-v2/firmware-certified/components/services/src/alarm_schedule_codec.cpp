// uses-cert: stamp-file GOLD F6DB-AFAB-5FEF-F5FD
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

/// How the records of one version are laid out.
// uses-cert: stamp GOLD 193B-F9F9-69F2-152E
struct BlobLayout {
    /// The version itself.
    std::uint8_t version;
    /// Bytes before the first record.
    std::size_t headerBytes;
    /// Bytes of one record.
    std::size_t recordBytes;
};

/// The layout of that version, or nothing for an unknown one.
// uses-cert: stamp GOLD 7418-1EC3-4A75-F35F
std::optional<BlobLayout> layoutOf(std::uint8_t version)
{
    if (version == kAlarmBlobVersion) {
        return BlobLayout{version, kAlarmBlobHeaderBytes, kAlarmEntryBytes};
    }
    if (version == kAlarmSecondBlobVersion) {
        return BlobLayout{version, kAlarmOldHeaderBytes, kAlarmRecordBytes};
    }
    if (version == kAlarmFirstBlobVersion) {
        return BlobLayout{version, kAlarmOldHeaderBytes,
                          kAlarmFirstRecordBytes};
    }
    return std::nullopt;
}

/// Checks that the count is possible and the length is the one it implies.
// uses-cert: stamp GOLD 0849-C93C-E299-7776
std::expected<void, AlarmBlobError> checkLength(
    std::span<const std::uint8_t> bytes, const BlobLayout& layout)
{
    const std::size_t envelope = layout.headerBytes + kWordBytes;
    if (bytes.size() < envelope) {
        return std::unexpected(AlarmBlobError::Corrupt);
    }
    const std::size_t count = bytes[kAlarmBlobCountOffset];
    if (count > kMaxAlarms ||
        bytes.size() != envelope + count * layout.recordBytes) {
        return std::unexpected(AlarmBlobError::Corrupt);
    }
    return {};
}

/// Checks the version first, then the length and the CRC-32; tells the
/// layout.
// uses-cert: stamp GOLD 905B-9D07-7C80-8632
std::expected<BlobLayout, AlarmBlobError> checkFrame(
    std::span<const std::uint8_t> bytes)
{
    if (bytes.empty()) {
        return std::unexpected(AlarmBlobError::Corrupt);
    }
    const auto layout = layoutOf(bytes[kAlarmBlobVersionOffset]);
    if (!layout) {
        return std::unexpected(AlarmBlobError::UnknownVersion);
    }
    if (const auto length = checkLength(bytes, *layout); !length) {
        return std::unexpected(length.error());
    }
    const std::size_t body = bytes.size() - kWordBytes;
    if (core::crc32(bytes.first(body)) != core::readU32Le(bytes, body)) {
        return std::unexpected(AlarmBlobError::Corrupt);
    }
    return *layout;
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

/// The bytes of the record at index of a checked frame.
// uses-cert: stamp GOLD CE72-6379-F9BC-F686
std::span<const std::uint8_t> storedRecord(
    std::span<const std::uint8_t> bytes, const BlobLayout& layout,
    std::size_t index)
{
    return bytes.subspan(layout.headerBytes + index * layout.recordBytes,
                         layout.recordBytes);
}

/// The alarm part of a stored record, in the current layout.
// uses-cert: stamp GOLD 9580-CB9E-31D0-5B81
std::vector<std::uint8_t> currentRecord(
    std::span<const std::uint8_t> stored, std::uint8_t version)
{
    if (version == kAlarmFirstBlobVersion) {
        return withWideVolume(stored, kAlarmVolumeOffset);
    }
    const auto alarm = stored.last(kAlarmRecordBytes);
    return {alarm.begin(), alarm.end()};
}

/// The row at index. A version without identities numbers from 1.
// uses-cert: stamp GOLD C4EF-7020-A769-26E7
std::expected<AlarmEntry, AlarmBlobError> entryAt(
    std::span<const std::uint8_t> bytes, const BlobLayout& layout,
    std::size_t index)
{
    const auto stored = storedRecord(bytes, layout, index);
    const auto id = AlarmId::make(
        layout.version == kAlarmBlobVersion
            ? core::readU32Le(stored, 0)
            : static_cast<std::uint32_t>(index) + kFirstAlarmId);
    const auto alarm = alarmAt(currentRecord(stored, layout.version));
    if (!id || !alarm) {
        return std::unexpected(AlarmBlobError::Corrupt);
    }
    return AlarmEntry{*id, *alarm};
}

/// The next identity: stored, or the one after the rows of an old version.
// uses-cert: stamp GOLD 71D5-1D96-65A6-C3D1
std::expected<AlarmId, AlarmBlobError> nextIdOf(
    std::span<const std::uint8_t> bytes, const BlobLayout& layout)
{
    const auto nextId = AlarmId::make(
        layout.version == kAlarmBlobVersion
            ? core::readU32Le(bytes, kAlarmBlobNextIdOffset)
            : bytes[kAlarmBlobCountOffset] + kFirstAlarmId);
    if (!nextId) {
        return std::unexpected(AlarmBlobError::Corrupt);
    }
    return *nextId;
}

/// All the rows of a checked frame, or Corrupt: never part of them.
// uses-cert: stamp GOLD 4DFF-DD50-548A-DC2D
std::expected<std::vector<AlarmEntry>, AlarmBlobError> readEntries(
    std::span<const std::uint8_t> bytes, const BlobLayout& layout)
{
    std::vector<AlarmEntry> entries;
    const std::size_t count = bytes[kAlarmBlobCountOffset];
    for (std::size_t index = 0; index < count; ++index) {
        const auto entry = entryAt(bytes, layout, index);
        if (!entry) {
            return std::unexpected(entry.error());
        }
        entries.push_back(*entry);
    }
    return entries;
}

/// The table of a checked frame, through the checks of restore.
// uses-cert: stamp GOLD 3D27-7B9A-E7C5-964E
std::expected<AlarmSchedule, AlarmBlobError> readTable(
    std::span<const std::uint8_t> bytes, const BlobLayout& layout)
{
    const auto entries = readEntries(bytes, layout);
    const auto nextId = nextIdOf(bytes, layout);
    if (!entries || !nextId) {
        return std::unexpected(AlarmBlobError::Corrupt);
    }
    const auto schedule = AlarmSchedule::restore(*entries, *nextId);
    if (!schedule) {
        return std::unexpected(AlarmBlobError::Corrupt);
    }
    return *schedule;
}

}  // namespace

// uses-cert: stamp GOLD D1C3-C91C-875F-4422
std::vector<std::uint8_t> AlarmScheduleCodec::encode(
    const AlarmSchedule& schedule)
{
    std::vector<std::uint8_t> bytes{
        kAlarmBlobVersion,
        static_cast<std::uint8_t>(schedule.entries().size())};
    core::appendU32Le(bytes, schedule.nextId().value());
    for (const AlarmEntry& entry : schedule.entries()) {
        core::appendU32Le(bytes, entry.id.value());
        appendRecord(bytes, entry.alarm.spec());
    }
    core::appendU32Le(bytes, core::crc32(bytes));
    return bytes;
}

// uses-cert: stamp GOLD F085-79B3-ADA2-61ED
std::expected<AlarmSchedule, AlarmBlobError> AlarmScheduleCodec::decode(
    std::span<const std::uint8_t> bytes)
{
    return checkFrame(bytes).and_then([bytes](const BlobLayout& layout) {
        return readTable(bytes, layout);
    });
}

}  // namespace svc
