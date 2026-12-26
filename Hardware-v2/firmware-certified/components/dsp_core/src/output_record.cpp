// uses-cert: stamp-file GOLD 8AF5-D8B4-B95F-DE07
/// @file
/// An output's settings to bytes and back.

#include "dsp/output_record.hpp"

#include <array>
#include <bit>
#include <tuple>

#include "core/little_endian.hpp"
#include "dsp/output_record_constants.hpp"

namespace dsp {

namespace {

// uses-cert: stamp GOLD 790B-8257-F5E7-0F48
void appendNumber(std::vector<std::uint8_t>& out, double value)
{
    const auto bits = std::bit_cast<std::uint64_t>(value);
    core::appendU32Le(out, static_cast<std::uint32_t>(bits));
    core::appendU32Le(
        out, static_cast<std::uint32_t>(bits >> kRecordHalfBits));
}

// uses-cert: stamp GOLD FE0C-C517-FE27-BC6A
double numberAt(std::span<const std::uint8_t> data, std::size_t at)
{
    const std::uint64_t low = core::readU32Le(data, at);
    const std::uint64_t high =
        core::readU32Le(data, at + kOutputDelayBytes);
    return std::bit_cast<double>(low | (high << kRecordHalfBits));
}

// uses-cert: stamp GOLD 4409-72D0-E4D9-95D2
ImportedBiquad stageAt(std::span<const std::uint8_t> data, std::size_t at)
{
    std::array<double, kImportedNumbers> numbers{};
    for (double& value : numbers) {
        value = numberAt(data, at);
        at += kRecordNumberBytes;
    }
    return std::apply(
        [](auto... number) { return ImportedBiquad{number...}; }, numbers);
}

// uses-cert: stamp GOLD 5086-B64D-BAA5-6383
OutputSettings settingsOf(std::span<const std::uint8_t> payload)
{
    OutputSettings settings = flatOutputSettings();
    settings.delay =
        std::chrono::milliseconds{core::readU32Le(payload, 0)};
    std::size_t at = kOutputDelayBytes;
    for (ImportedBiquad& stage : settings.correction) {
        stage = stageAt(payload, at);
        at += kImportedNumbers * kRecordNumberBytes;
    }
    return settings;
}

}  // namespace

// uses-cert: stamp GOLD 95B7-5860-6CDB-DCD2
OutputSettings flatOutputSettings()
{
    OutputSettings settings{{}, std::chrono::milliseconds{0}};
    settings.correction.fill({1, 0, 0, 0, 0});
    return settings;
}

// uses-cert: stamp GOLD 5376-FBE6-717A-49C9
std::vector<std::uint8_t> OutputRecord::encode(const OutputSettings& settings)
{
    std::vector<std::uint8_t> out = openRecord(SoundRecordKind::Output);
    core::appendU32Le(
        out, static_cast<std::uint32_t>(settings.delay.count()));
    for (const ImportedBiquad& stage : settings.correction) {
        for (const double value :
             {stage.b0, stage.b1, stage.b2, stage.a1, stage.a2}) {
            appendNumber(out, value);
        }
    }
    return sealedRecord(std::move(out));
}

// uses-cert: stamp GOLD DF8F-82C9-3E6A-8CE5
std::vector<std::uint8_t> OutputRecord::empty()
{
    return sealedRecord(openRecord(SoundRecordKind::Output));
}

std::expected<std::optional<OutputSettings>, RecordError>
// uses-cert: stamp GOLD 6521-2C82-3B3C-DE4E
OutputRecord::decode(std::span<const std::uint8_t> bytes)
{
    const auto payload = payloadOf(bytes, SoundRecordKind::Output);
    if (!payload) {
        return std::unexpected(payload.error());
    }
    if (payload->empty()) {
        return std::optional<OutputSettings>{};
    }
    if (payload->size() != kOutputPayloadBytes) {
        return std::unexpected(RecordError::Corrupt);
    }
    return std::optional{settingsOf(*payload)};
}

}  // namespace dsp
