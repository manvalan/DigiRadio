// uses-cert: stamp-file GOLD 848D-B8F1-4E29-1D58
/// @file
/// Checks and decoding of the DSP program image.

#include "dsp/program_image.hpp"

#include <algorithm>

namespace dsp {

namespace {

using Bytes = std::span<const std::uint8_t>;
using Records = std::vector<ImageRecord>;

/// Reads the 16-bit number at the start of the bytes, high byte first.
// uses-cert: stamp GOLD FFFD-01F6-86ED-3CF4
std::uint16_t bigEndian(Bytes bytes)
{
    return static_cast<std::uint16_t>((bytes[0] << kByteBits) | bytes[1]);
}

/// True when the whole write, in whole words, stays inside one zone.
// uses-cert: stamp GOLD B646-FAF2-DB71-0C04
bool insideZone(const ImageRecord& record)
{
    const std::size_t size = record.data.size();
    return std::ranges::any_of(kImageZones, [&](const ImageZone& zone) {
        return size % zone.wordBytes == 0 && record.address >= zone.first
            && record.address + size / zone.wordBytes <= zone.end;
    });
}

/// True when the record may be given to the chip. An unknown kind may not.
// uses-cert: stamp GOLD 449D-DE3F-2135-29B5
bool isAllowed(const ImageRecord& record)
{
    if (record.data.empty()) {
        return false;
    }
    if (record.kind == RecordKind::Delay) {
        return record.address == kDelayAddress
            && record.data.size() == kDelayBytes;
    }
    return record.kind == RecordKind::Write && insideZone(record);
}

/// Decodes the record at the start of the bytes, if it is complete.
// uses-cert: stamp GOLD 3C29-03CA-C400-1459
std::expected<ImageRecord, DspError> recordAt(Bytes bytes)
{
    if (bytes.size() < kRecordHeaderBytes) {
        return std::unexpected(DspError::BadImage);
    }
    const std::size_t length = bigEndian(bytes.subspan(kRecordLengthOffset));
    if (bytes.size() - kRecordHeaderBytes < length) {
        return std::unexpected(DspError::BadImage);
    }
    return ImageRecord{static_cast<RecordKind>(bytes[0]),
        bigEndian(bytes.subspan(kRecordAddressOffset)),
        bytes.subspan(kRecordHeaderBytes, length)};
}

/// Decodes exactly count allowed records that use up all the bytes.
// uses-cert: stamp GOLD 4A65-5E23-9460-15A7
std::expected<Records, DspError> recordsIn(Bytes rest, std::size_t count)
{
    Records records;
    while (records.size() < count) {
        const auto record = recordAt(rest);
        if (!record || !isAllowed(*record)) {
            return std::unexpected(DspError::BadImage);
        }
        records.push_back(*record);
        rest = rest.subspan(kRecordHeaderBytes + record->data.size());
    }
    if (records.empty() || !rest.empty()) {
        return std::unexpected(DspError::BadImage);
    }
    return records;
}

/// True when the bytes open with a header of the known format.
// uses-cert: stamp GOLD 293A-6D59-27B2-F28F
bool hasKnownHeader(Bytes bytes)
{
    return bytes.size() >= kImageHeaderBytes
        && std::ranges::equal(bytes.first(kImageMagic.size()), kImageMagic)
        && bytes[kImageVersionOffset] == kImageVersion;
}

}  // namespace

// uses-cert: stamp GOLD 873A-4A1C-0F5C-FF01
std::expected<ProgramImage, DspError> ProgramImage::parse(Bytes bytes)
{
    if (!hasKnownHeader(bytes)) {
        return std::unexpected(DspError::BadImage);
    }
    const std::size_t count = bigEndian(bytes.subspan(kImageCountOffset));
    auto records = recordsIn(bytes.subspan(kImageHeaderBytes), count);
    if (!records) {
        return std::unexpected(records.error());
    }
    return ProgramImage{std::move(*records)};
}

}  // namespace dsp
