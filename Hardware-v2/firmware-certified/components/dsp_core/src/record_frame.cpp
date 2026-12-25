// uses-cert: stamp-file GOLD 7E60-304D-50CD-0171
/// @file
/// The frame of the stored sound records.

#include "dsp/record_frame.hpp"

#include <utility>

#include "core/crc32.hpp"
#include "core/little_endian.hpp"

namespace dsp {

namespace {

/// Whether the record is long enough and its CRC-32 matches.
// uses-cert: stamp GOLD 821D-4136-9592-DCD1
bool undamaged(std::span<const std::uint8_t> record)
{
    if (record.size() < kRecordFrameBytes) {
        return false;
    }
    const std::size_t body = record.size() - kRecordCrcBytes;
    return core::crc32(record.first(body)) == core::readU32Le(record, body);
}

/// The version written now for that kind.
// uses-cert: stamp GOLD 6906-1F14-67DD-2B05
std::uint8_t newestVersionOf(SoundRecordKind kind)
{
    return kind == SoundRecordKind::ActiveSound ? kActiveRecordVersion
                                           : kRecordVersion;
}

}  // namespace

// uses-cert: stamp GOLD 05AA-AF5B-F567-E3E7
std::vector<std::uint8_t> openRecord(SoundRecordKind kind)
{
    return {static_cast<std::uint8_t>(kind), newestVersionOf(kind)};
}

// uses-cert: stamp GOLD F036-2F80-041A-AFCA
std::vector<std::uint8_t> sealedRecord(std::vector<std::uint8_t> record)
{
    core::appendU32Le(record, core::crc32(record));
    return record;
}

// uses-cert: stamp GOLD AB12-C370-686D-B2D8
std::expected<std::span<const std::uint8_t>, RecordError> payloadOf(
    std::span<const std::uint8_t> record, SoundRecordKind kind)
{
    if (!undamaged(record) || record[kRecordKindOffset] !=
                                  static_cast<std::uint8_t>(kind)) {
        return std::unexpected(RecordError::Corrupt);
    }
    if (record[kRecordVersionOffset] > newestVersionOf(kind)) {
        return std::unexpected(RecordError::NewerVersion);
    }
    if (record[kRecordVersionOffset] < kOldestRecordVersion) {
        return std::unexpected(RecordError::Corrupt);
    }
    return record.subspan(kSoundRecordHeaderBytes,
                          record.size() - kRecordFrameBytes);
}

}  // namespace dsp
