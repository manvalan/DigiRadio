// uses-cert: stamp-file GOLD 05AE-B534-8650-8E47
/// @file
/// The crystal records.

#include "radio/xtal_record.hpp"

#include "core/crc32.hpp"
#include "core/little_endian.hpp"
#include "radio/radio_constants.hpp"

namespace radio {

namespace {

/// The values as they are stored, before any check.
// uses-cert: stamp GOLD A4F3-58DD-E315-807D
struct RawCrystal {
    /// IBIAS.
    std::uint8_t bias;
    /// CTUN.
    std::uint8_t trim;
    /// Frequency in Hz.
    std::uint32_t hertz;
};

/// A record of these raw values; Corrupt when one is out of range.
// uses-cert: stamp GOLD C2EB-824F-FBB7-B96C
RecordRead checked(const RawCrystal& raw) noexcept
{
    const auto bias = CrystalBias::make(raw.bias);
    const auto trim = CrystalTrim::make(raw.trim);
    const auto crystal = CrystalFrequency::make(core::Frequency<core::Hz>(
        static_cast<core::Frequency<core::Hz>::Rep>(raw.hertz)));
    if (!bias || !trim || !crystal) {
        return RecordRead::failed(RecordState::Corrupt);
    }
    return RecordRead::valid({*bias, *crystal, *trim});
}

/// The CRC-32 of the bytes before the CRC field.
// uses-cert: stamp GOLD 12DE-6A9A-EA4A-CB67
std::uint32_t bodyCrc(std::span<const std::uint8_t> record) noexcept
{
    return core::crc32(record.first(kXtalCrcAt));
}

/// Writes four bytes, the lowest first.
// uses-cert: stamp GOLD D60B-9D09-CBAC-5396
void putLe32(std::span<std::uint8_t> out, std::uint32_t value) noexcept
{
    for (std::uint8_t& byte : out) {
        byte = static_cast<std::uint8_t>(value);
        value >>= kBitsPerByte;
    }
}

/// The four bytes of the legacy frequency, the highest first.
// uses-cert: stamp GOLD A645-CF30-F6DC-154A
std::uint32_t readBe32(std::span<const std::uint8_t> bytes) noexcept
{
    std::uint32_t value = 0;
    for (const std::uint8_t byte : bytes) {
        value = (value << kBitsPerByte) | byte;
    }
    return value;
}

/// Whether the record has the right length, version and CRC.
// uses-cert: stamp GOLD 1818-1CB5-8AC1-FD59
bool isSound(std::span<const std::uint8_t> bytes) noexcept
{
    return bytes.size() == kXtalRecordBytes &&
           bytes[kXtalVersionAt] == kXtalRecordVersion &&
           core::readU32Le(bytes, kXtalCrcAt) == bodyCrc(bytes);
}

}  // namespace

// uses-cert: stamp GOLD ECBB-333D-8E10-900A
RecordRead::RecordRead(RecordState state,
                       std::optional<PowerUpParams> params) noexcept
    : state_(state), params_(params)
{
}

// uses-cert: stamp GOLD EBEA-0156-3B9F-EA12
RecordRead RecordRead::valid(const PowerUpParams& params) noexcept
{
    return {RecordState::Valid, params};
}

// uses-cert: stamp GOLD 6B9A-ADA7-C141-F145
RecordRead RecordRead::failed(RecordState state) noexcept
{
    const RecordState why =
        state == RecordState::Valid ? RecordState::Corrupt : state;
    return {why, std::nullopt};
}

// uses-cert: stamp GOLD 1F26-A2A8-9E16-048D
RecordState RecordRead::state() const noexcept
{
    return state_;
}

// uses-cert: stamp GOLD C09C-291A-4B72-F694
std::optional<PowerUpParams> RecordRead::params() const noexcept
{
    return params_;
}

// uses-cert: stamp GOLD 7E89-25DC-DC90-916A
XtalRecordBytes encodeXtalRecord(const PowerUpParams& params) noexcept
{
    XtalRecordBytes record{};
    record[kXtalVersionAt] = kXtalRecordVersion;
    record[kXtalBiasAt] = params.bias.value();
    record[kXtalTrimAt] = params.trim.value();
    const auto hertz =
        static_cast<std::uint32_t>(params.crystal.value().value());
    putLe32(std::span(record).subspan(kXtalFrequencyAt,
                                      kXtalCrcAt - kXtalFrequencyAt),
            hertz);
    putLe32(std::span(record).subspan(kXtalCrcAt), bodyCrc(record));
    return record;
}

// uses-cert: stamp GOLD 6061-F4C5-9488-8EB9
RecordRead decodeXtalRecord(std::span<const std::uint8_t> bytes) noexcept
{
    if (!isSound(bytes)) {
        return RecordRead::failed(RecordState::Corrupt);
    }
    return checked({bytes[kXtalBiasAt], bytes[kXtalTrimAt],
                    core::readU32Le(bytes, kXtalFrequencyAt)});
}

// uses-cert: stamp GOLD 3ECD-2FE9-7D9B-99D0
RecordRead decodeLegacyXtal(
    std::span<const std::uint8_t, kLegacyXtalBytes> bytes) noexcept
{
    const std::uint32_t hertz =
        readBe32(bytes.subspan<kLegacyFrequencyAt>());
    if (hertz == kErasedWord) {
        return RecordRead::failed(RecordState::Absent);
    }
    return checked({bytes[kLegacyBiasAt], bytes[kLegacyTrimAt], hertz});
}

}  // namespace radio
