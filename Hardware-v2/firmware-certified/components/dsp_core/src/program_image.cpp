// uses-cert: stamp-file GOLD C64F-DFBF-61D1-9318
/// @file
/// Checks and decoding of the DSP program image.

#include "dsp/program_image.hpp"

#include <algorithm>

#include "dsp/big_endian.hpp"
#include "dsp/dsp_constants.hpp"
#include "dsp/zone_fit.hpp"

namespace dsp {

namespace {

using Bytes = std::span<const std::uint8_t>;
using Records = std::vector<ImageRecord>;

/// Reads the 16-bit number at the start of the bytes.
// uses-cert: stamp GOLD 49EB-84EF-4D1F-C473
std::uint16_t number16(Bytes bytes)
{
    return static_cast<std::uint16_t>(
        readBigEndian(bytes.first(kRegisterBytes)));
}

/// True when the record may be given to the chip. An unknown kind may not.
// uses-cert: stamp GOLD 87CF-DFEB-B7F5-DCAA
bool isAllowed(const ImageRecord& record)
{
    if (record.data.empty()) {
        return false;
    }
    if (record.kind == RecordKind::Delay) {
        return record.address == kDelayAddress
            && record.data.size() == kDelayBytes;
    }
    return record.kind == RecordKind::Write
        && insideImageZone(record.address, record.data.size());
}

/// Decodes the record at the start of the bytes, if it is complete.
// uses-cert: stamp GOLD F80E-08F6-F64E-9997
std::expected<ImageRecord, DspError> recordAt(Bytes bytes)
{
    if (bytes.size() < kRecordHeaderBytes) {
        return std::unexpected(DspError::BadImage);
    }
    const std::size_t length = number16(bytes.subspan(kRecordLengthOffset));
    if (bytes.size() - kRecordHeaderBytes < length) {
        return std::unexpected(DspError::BadImage);
    }
    return ImageRecord{static_cast<RecordKind>(bytes[0]),
        number16(bytes.subspan(kRecordAddressOffset)),
        bytes.subspan(kRecordHeaderBytes, length)};
}

/// Decodes exactly count allowed records that use up all the bytes.
// uses-cert: stamp GOLD 6F0F-884F-E8C8-BE07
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
// uses-cert: stamp GOLD BAC2-FC6A-3B2D-E5E8
bool hasKnownHeader(Bytes bytes)
{
    return bytes.size() >= kImageHeaderBytes
        && std::ranges::equal(bytes.first(kImageMagic.size()), kImageMagic)
        && bytes[kImageVersionOffset] == kImageVersion;
}

}  // namespace

// uses-cert: stamp GOLD D6D7-5106-9822-A332
std::expected<ProgramImage, DspError> ProgramImage::parse(Bytes bytes)
{
    if (!hasKnownHeader(bytes)) {
        return std::unexpected(DspError::BadImage);
    }
    const std::size_t count = number16(bytes.subspan(kImageCountOffset));
    auto records = recordsIn(bytes.subspan(kImageHeaderBytes), count);
    if (!records) {
        return std::unexpected(records.error());
    }
    return ProgramImage{std::move(*records)};
}

}  // namespace dsp
