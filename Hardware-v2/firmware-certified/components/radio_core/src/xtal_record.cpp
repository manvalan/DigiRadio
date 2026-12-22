// uses-cert: stamp-file GOLD 1FB8-5B95-386C-2862
/// @file
/// The crystal records.

#include "radio/xtal_record.hpp"

#include "core/crc32.hpp"
#include "core/little_endian.hpp"
#include "radio/radio_constants.hpp"

namespace radio {

namespace {

/// The values as they are stored, before any check.
// uses-cert: stamp GOLD CC9D-C8B8-A492-555C
struct RawCrystal {
    /// IBIAS.
    std::uint8_t bias;
    /// CTUN.
    std::uint8_t trim;
    /// Frequency in Hz.
    std::uint32_t hertz;
};

/// A record of these raw values; Corrupt when one is out of range.
// uses-cert: stamp GOLD 5A92-7A57-149F-4CAD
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
// uses-cert: stamp GOLD 2366-3A64-18F9-0B83
std::uint32_t bodyCrc(std::span<const std::uint8_t> record) noexcept
{
    return core::crc32(record.first(kXtalCrcAt));
}

/// Writes four bytes, the lowest first.
// uses-cert: stamp GOLD 0600-CD3F-0CBD-0C30
void putLe32(std::span<std::uint8_t> out, std::uint32_t value) noexcept
{
    for (std::uint8_t& byte : out) {
        byte = static_cast<std::uint8_t>(value);
        value >>= kBitsPerByte;
    }
}

/// The four bytes of the legacy frequency, the highest first.
// uses-cert: stamp GOLD 89EA-B3E3-8FEE-37E0
std::uint32_t readBe32(std::span<const std::uint8_t> bytes) noexcept
{
    std::uint32_t value = 0;
    for (const std::uint8_t byte : bytes) {
        value = (value << kBitsPerByte) | byte;
    }
    return value;
}

/// Whether the record has the right length, version and CRC.
// uses-cert: stamp GOLD 6893-DCC5-B0E7-BC66
bool isSound(std::span<const std::uint8_t> bytes) noexcept
{
    return bytes.size() == kXtalRecordBytes &&
           bytes[kXtalVersionAt] == kXtalRecordVersion &&
           core::readU32Le(bytes, kXtalCrcAt) == bodyCrc(bytes);
}

}  // namespace

// uses-cert: stamp GOLD DFF4-E7CA-575C-63FC
RecordRead::RecordRead(RecordState state,
                       std::optional<PowerUpParams> params) noexcept
    : state_(state), params_(params)
{
}

// uses-cert: stamp GOLD 93D8-8964-7E92-091D
RecordRead RecordRead::valid(const PowerUpParams& params) noexcept
{
    return {RecordState::Valid, params};
}

// uses-cert: stamp GOLD EFB6-DDA5-BEDF-8385
RecordRead RecordRead::failed(RecordState state) noexcept
{
    const RecordState why =
        state == RecordState::Valid ? RecordState::Corrupt : state;
    return {why, std::nullopt};
}

// uses-cert: stamp GOLD 758B-6112-DBAB-7C0B
RecordState RecordRead::state() const noexcept
{
    return state_;
}

// uses-cert: stamp GOLD 8D9D-2567-9F93-48A3
std::optional<PowerUpParams> RecordRead::params() const noexcept
{
    return params_;
}

// uses-cert: stamp GOLD A640-CE07-C0C2-878F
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

// uses-cert: stamp GOLD AE9F-E5E4-BC70-4466
RecordRead decodeXtalRecord(std::span<const std::uint8_t> bytes) noexcept
{
    if (!isSound(bytes)) {
        return RecordRead::failed(RecordState::Corrupt);
    }
    return checked({bytes[kXtalBiasAt], bytes[kXtalTrimAt],
                    core::readU32Le(bytes, kXtalFrequencyAt)});
}

// uses-cert: stamp GOLD 1265-FD0E-F26A-D6DA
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
