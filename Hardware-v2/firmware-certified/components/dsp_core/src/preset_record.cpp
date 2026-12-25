// uses-cert: stamp-file GOLD 59D8-3036-486F-5A07
/// @file
/// Byte layout of a stored preset.

#include "dsp/preset_record.hpp"

#include <algorithm>
#include <string>

#include "core/little_endian.hpp"
#include "dsp/factory_presets.hpp"
#include "dsp/preset_record_constants.hpp"

namespace dsp {

namespace {

using Bytes = std::span<const std::uint8_t>;
using Record = std::vector<std::uint8_t>;

/// Appends the length of the name and the name, padded with zeros.
// uses-cert: stamp GOLD 9A2B-4C04-8354-B06F
void appendName(Record& out, const PresetName& name)
{
    const std::string_view text = name.view();
    out.push_back(static_cast<std::uint8_t>(text.size()));
    out.insert(out.end(), text.begin(), text.end());
    out.insert(out.end(), kPresetNameMaxBytes - text.size(), 0);
}

/// Appends one band.
// uses-cert: stamp GOLD 0290-AF29-DC33-31AA
void appendBand(Record& out, const CurveBand& band)
{
    out.push_back(byteOf(kStoredBandTypes, band.type));
    core::appendU16Le(
        out,
        static_cast<std::uint16_t>(band.frequency.value().value()));
    core::appendU16Le(
        out, static_cast<std::uint16_t>(band.quality.value().value()));
    core::appendU16Le(
        out, static_cast<std::uint16_t>(band.gain.value().value()));
}

/// The stored name, if its length is allowed and only zeros follow it.
// uses-cert: stamp GOLD 388D-A12A-6A7D-0C15
std::optional<PresetName> nameOf(Bytes payload)
{
    const std::size_t length = payload[kPresetNameLengthOffset];
    const Bytes field =
        payload.subspan(kPresetNameOffset, kPresetNameMaxBytes);
    if (length > field.size() ||
        !std::ranges::all_of(field.subspan(length),
                             [](std::uint8_t byte) { return byte == 0; })) {
        return std::nullopt;
    }
    const std::string text(field.begin(), field.begin() + length);
    const auto name = PresetName::make(text);
    if (!name) {
        return std::nullopt;
    }
    return *name;
}

/// The stored band, if its four values are valid.
// uses-cert: stamp GOLD 4A05-3092-7A0B-EB81
std::optional<CurveBand> bandAt(Bytes band)
{
    const auto type =
        choiceAt(kStoredBandTypes, band[kStoredBandTypeOffset]);
    const auto frequency = core::EqFrequency::make(core::Frequency<core::Hz>(
        core::readU16Le(band, kStoredBandFrequencyOffset)));
    const auto quality = core::QFactor::make(core::Ratio<core::percent>(
        core::readU16Le(band, kStoredBandQualityOffset)));
    const auto gain = core::EqGain::make(core::Level<core::ddB>(
        static_cast<std::int16_t>(
            core::readU16Le(band, kStoredBandGainOffset))));
    if (!type || !frequency || !quality || !gain) {
        return std::nullopt;
    }
    return CurveBand{*type, *frequency, *quality, *gain};
}

/// The stored curve, or nothing when one band is refused.
// uses-cert: stamp GOLD 6D69-A78C-9B49-0B21
std::optional<EqCurve> curveOf(Bytes payload)
{
    // Every band is replaced; the neutral ones only give the array a value.
    CurveBands bands = factoryCurve(FactoryPreset::Neutral).bands();
    std::size_t at = kPresetBandsOffset;
    for (CurveBand& band : bands) {
        const auto stored = bandAt(payload.subspan(at, kStoredBandBytes));
        if (!stored) {
            return std::nullopt;
        }
        band = *stored;
        at += kStoredBandBytes;
    }
    return EqCurve(bands);
}

/// The preset of a whole payload, or Corrupt.
// uses-cert: stamp GOLD AC22-9E9F-D4D3-0ECD
std::expected<std::optional<EqPreset>, RecordError> presetOf(Bytes payload)
{
    if (payload.empty()) {
        return std::nullopt;
    }
    if (payload.size() != kPresetPayloadBytes) {
        return std::unexpected(RecordError::Corrupt);
    }
    const auto name = nameOf(payload);
    const auto curve = curveOf(payload);
    if (!name || !curve) {
        return std::unexpected(RecordError::Corrupt);
    }
    return EqPreset{*name, *curve};
}

}  // namespace

// uses-cert: stamp GOLD 7713-C448-D96B-6334
std::vector<std::uint8_t> PresetRecord::encode(const EqPreset& preset)
{
    Record record = openRecord(RecordKind::Preset);
    appendName(record, preset.name);
    for (const CurveBand& band : preset.curve.bands()) {
        appendBand(record, band);
    }
    return sealedRecord(record);
}

// uses-cert: stamp GOLD AC12-8FEB-9034-6FA0
std::vector<std::uint8_t> PresetRecord::empty()
{
    return sealedRecord(openRecord(RecordKind::Preset));
}

// uses-cert: stamp GOLD 96F0-5BF3-1394-6E5C
std::expected<std::optional<EqPreset>, RecordError> PresetRecord::decode(
    std::span<const std::uint8_t> bytes)
{
    return payloadOf(bytes, RecordKind::Preset).and_then(presetOf);
}

}  // namespace dsp
