// uses-cert: stamp-file GOLD 492C-3816-D339-CC45
/// @file
/// Byte layout of the stored profiles.

#include "svc/profile_codec.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <variant>

#include "core/constants.hpp"
#include "core/crc32.hpp"
#include "core/little_endian.hpp"
#include "svc/profile_constants.hpp"

namespace svc {

namespace {

using Bytes = std::span<const std::uint8_t>;
using Bands = std::array<core::EqStage, core::kEqStageCount>;

/// Appends two little-endian bytes.
// uses-cert: stamp GOLD 1DE9-CDBF-D80F-FE03
void appendU16(std::vector<std::uint8_t>& out, std::uint16_t value)
{
    out.push_back(static_cast<std::uint8_t>(value));
    out.push_back(static_cast<std::uint8_t>(value >> core::kByteBits));
}

/// The number in the two little-endian bytes at the offset.
// uses-cert: stamp GOLD A162-C728-09EE-06C5
std::uint16_t readU16(Bytes bytes, std::size_t at)
{
    return static_cast<std::uint16_t>(bytes[at] |
                                      (bytes[at + 1] << core::kByteBits));
}

/// The signed number in the two bytes at the offset.
// uses-cert: stamp GOLD 8785-E7F8-F7B5-AF19
core::Level<core::ddB> levelAt(Bytes bytes, std::size_t at)
{
    return core::Level<core::ddB>(
        static_cast<std::int16_t>(readU16(bytes, at)));
}

/// Appends a level as two bytes.
// uses-cert: stamp GOLD BEEF-0AC9-6E6C-41CE
void appendLevel(std::vector<std::uint8_t>& out,
                 core::Level<core::ddB> level)
{
    appendU16(out, static_cast<std::uint16_t>(level.value()));
}

/// Appends a stage; a factory one is all zeros.
// uses-cert: stamp GOLD 7E45-116A-F382-F466
void appendStage(std::vector<std::uint8_t>& out, const core::EqStage& stage)
{
    const auto* band = std::get_if<core::EqBand>(&stage);
    if (band == nullptr) {
        out.insert(out.end(), kStageRecordBytes, 0);
        return;
    }
    out.push_back(kBandStageKind);
    appendU16(out, static_cast<std::uint16_t>(band->frequency.value().value()));
    appendU16(out, static_cast<std::uint16_t>(band->quality.value().value()));
    appendLevel(out, band->gain.value());
}

/// Appends the record of one profile.
// uses-cert: stamp GOLD 223B-45C5-F308-3BB2
void appendProfile(std::vector<std::uint8_t>& out,
                   const core::SoundProfile& profile)
{
    for (std::uint8_t number = 0; number < core::kEqStageCount; ++number) {
        appendStage(out, profile.stage(
                             core::EqStageIndex::make(number).value()));
    }
    appendLevel(out, profile.level().value());
    out.push_back(static_cast<std::uint8_t>(profile.loudness()));
    out.push_back(static_cast<std::uint8_t>(profile.bass().mode));
    out.push_back(static_cast<std::uint8_t>(
        profile.bass().intensity.value().value()));
}

/// The band of a stored stage, if its three values are valid.
// uses-cert: stamp GOLD 8EE2-F2D8-B7CE-54CD
std::optional<core::EqStage> bandAt(Bytes stage)
{
    const auto frequency = core::EqFrequency::make(core::Frequency<core::Hz>(
        readU16(stage, kStageFrequencyOffset)));
    const auto quality = core::QFactor::make(core::Ratio<core::percent>(
        readU16(stage, kStageQualityOffset)));
    const auto gain = core::EqGain::make(levelAt(stage, kStageGainOffset));
    if (!frequency || !quality || !gain) {
        return std::nullopt;
    }
    return core::EqBand{*frequency, *quality, *gain};
}

/// The stored stage, if it is one encode writes.
// uses-cert: stamp GOLD CCD7-9F57-6390-F2D0
std::optional<core::EqStage> stageAt(Bytes stage)
{
    if (stage[kStageKindOffset] == kBandStageKind) {
        return bandAt(stage);
    }
    const bool zeros = std::ranges::all_of(
        stage, [](std::uint8_t byte) { return byte == 0; });
    if (!zeros) {
        return std::nullopt;
    }
    return core::FactoryStage{};
}

/// All the stages of a record, or nothing when one is refused.
// uses-cert: stamp GOLD A5CF-0F32-8BE5-E7EC
std::optional<Bands> bandsAt(Bytes record)
{
    Bands bands;
    for (std::size_t number = 0; number < bands.size(); ++number) {
        const auto stage = stageAt(record.subspan(
            number * kStageRecordBytes, kStageRecordBytes));
        if (!stage) {
            return std::nullopt;
        }
        bands[number] = *stage;
    }
    return bands;
}

/// The bass setting of a record.
// uses-cert: stamp GOLD F9E9-A056-9262-32BF
std::optional<core::BassEnhancer> bassAt(Bytes record)
{
    const std::uint8_t mode = record[kRecordBassModeOffset];
    const auto intensity = core::BassIntensity::make(
        core::Ratio<core::percent>(record[kRecordBassIntensityOffset]));
    if (mode > static_cast<std::uint8_t>(core::BassEnhancerMode::On) ||
        !intensity) {
        return std::nullopt;
    }
    return core::BassEnhancer{static_cast<core::BassEnhancerMode>(mode),
                              *intensity};
}

/// The parts of a record, each inside its range.
// uses-cert: stamp GOLD 316B-08E0-667D-258F
std::optional<core::SoundProfileParts> partsAt(Bytes record)
{
    const auto bands = bandsAt(record);
    const auto level =
        core::TrimGain::make(levelAt(record, kRecordLevelOffset));
    const std::uint8_t loudness = record[kRecordLoudnessOffset];
    const auto bass = bassAt(record);
    if (!bands || !level || !bass ||
        loudness > static_cast<std::uint8_t>(core::LoudnessMode::On)) {
        return std::nullopt;
    }
    return core::SoundProfileParts{
        *bands, *level, static_cast<core::LoudnessMode>(loudness), *bass};
}

/// The profile of a record, through the checks of SoundProfile.
// uses-cert: stamp GOLD D2CA-04CB-DCD2-FE1C
std::optional<core::SoundProfile> profileAt(Bytes record)
{
    const auto parts = partsAt(record);
    if (!parts) {
        return std::nullopt;
    }
    const auto profile = core::SoundProfile::make(*parts);
    if (!profile) {
        return std::nullopt;
    }
    return *profile;
}

/// The records of the frame, after checking the version first, then the
/// length and the CRC-32.
// uses-cert: stamp GOLD DB78-1179-879E-FD61
std::expected<Bytes, ProfileDecodeError> recordsOf(Bytes bytes)
{
    if (!bytes.empty() && bytes.front() != kProfileBlobVersion) {
        return std::unexpected(ProfileDecodeError::UnknownVersion);
    }
    if (bytes.size() != kProfileBlobBytes) {
        return std::unexpected(ProfileDecodeError::Corrupt);
    }
    const std::size_t body = bytes.size() - kProfileCrcBytes;
    if (core::crc32(bytes.first(body)) != core::readU32Le(bytes, body)) {
        return std::unexpected(ProfileDecodeError::Corrupt);
    }
    return bytes.subspan(kProfileHeaderBytes, body - kProfileHeaderBytes);
}

/// All the records, or Corrupt: never part of them.
// uses-cert: stamp GOLD A976-5B6C-48B4-A165
std::expected<ProfileSet, ProfileDecodeError> readRecords(Bytes records)
{
    ProfileSet set = ProfileSet::factory();
    for (const ProfiledSource source : kProfiledSources) {
        const auto profile = profileAt(records.subspan(
            static_cast<std::size_t>(source) * kProfileRecordBytes,
            kProfileRecordBytes));
        if (!profile) {
            return std::unexpected(ProfileDecodeError::Corrupt);
        }
        set = set.with(source, *profile);
    }
    return set;
}

}  // namespace

// uses-cert: stamp GOLD B82E-D10C-D1B8-9CF0
std::vector<std::uint8_t> ProfileCodec::encode(const ProfileSet& set)
{
    std::vector<std::uint8_t> bytes{kProfileBlobVersion};
    for (const ProfiledSource source : kProfiledSources) {
        appendProfile(bytes, set.of(source));
    }
    core::appendU32Le(bytes, core::crc32(bytes));
    return bytes;
}

// uses-cert: stamp GOLD 2403-5D5C-69C0-98A8
std::expected<ProfileSet, ProfileDecodeError> ProfileCodec::decode(
    std::span<const std::uint8_t> bytes)
{
    return recordsOf(bytes).and_then(readRecords);
}

}  // namespace svc
