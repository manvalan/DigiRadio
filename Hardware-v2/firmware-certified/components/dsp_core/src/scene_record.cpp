// uses-cert: stamp-file GOLD 4307-9128-4B1A-9BC6
/// @file
/// Byte layout of a stored scene.

#include "dsp/scene_record.hpp"

#include "core/little_endian.hpp"
#include "dsp/factory_scenes.hpp"
#include "dsp/scene_record_constants.hpp"

namespace dsp {

namespace {

using Bytes = std::span<const std::uint8_t>;
using Record = std::vector<std::uint8_t>;
using mixer::ChannelGain;
using mixer::MixScene;
using mixer::OutputStrip;

/// Appends a gain as two bytes.
// uses-cert: stamp GOLD B4CE-2DC5-70D3-0DD2
void appendGain(Record& out, ChannelGain gain)
{
    core::appendU16Le(out,
                      static_cast<std::uint16_t>(gain.value().value()));
}

/// Appends the routing and the power of an output.
// uses-cert: stamp GOLD F498-F639-37A4-D6BC
void appendSwitches(Record& out, const OutputStrip& strip)
{
    out.push_back(byteOf(kStoredRoutings, strip.routing));
    out.push_back(byteOf(kStoredPowers, strip.power));
}

/// The gain stored at the offset, if in range.
// uses-cert: stamp GOLD D7A4-3DA9-7DDB-59E9
std::optional<ChannelGain> gainAt(Bytes payload, std::size_t at)
{
    const auto level = static_cast<std::int16_t>(
        core::readU16Le(payload, at));
    const auto gain = ChannelGain::make(core::Level<core::ddB>(level));
    if (!gain) {
        return std::nullopt;
    }
    return *gain;
}

/// The output of that gain with the switches stored at the offset.
// uses-cert: stamp GOLD B0B7-E571-ACAE-7133
std::optional<OutputStrip> outputAt(Bytes payload, std::size_t at,
                                    std::optional<ChannelGain> gain)
{
    const auto routing =
        choiceAt(kStoredRoutings, payload[at + kStoredRoutingOffset]);
    const auto power =
        choiceAt(kStoredPowers, payload[at + kStoredPowerOffset]);
    if (!gain || !routing || !power) {
        return std::nullopt;
    }
    return OutputStrip{*gain, MuteState::Passing, *routing, *power};
}

/// The scene with that output, if the strip is whole and allowed.
// uses-cert: stamp GOLD A448-2F45-3D7D-B9C5
std::optional<MixScene> withStored(const MixScene& scene, MixerOutput output,
                                   const std::optional<OutputStrip>& strip)
{
    if (!strip) {
        return std::nullopt;
    }
    const auto next = scene.withOutput(output, *strip);
    if (!next) {
        return std::nullopt;
    }
    return *next;
}

/// The scene with the stored inputs.
// uses-cert: stamp GOLD B59A-27B8-8728-3F6F
std::optional<MixScene> withInputs(MixScene scene, Bytes payload)
{
    std::size_t at = 0;
    for (const MixerInput input : kStoredInputs) {
        const auto gain = gainAt(payload, at);
        if (!gain) {
            return std::nullopt;
        }
        scene = scene.withInput(input, {*gain, MuteState::Passing});
        at += kStoredLevelBytes;
    }
    return scene;
}

/// The scene with the stored outputs: the speaker, then the levelled ones.
// uses-cert: stamp GOLD A84D-B684-BC3E-9300
std::optional<MixScene> withOutputs(const MixScene& scene, Bytes payload)
{
    auto next = withStored(
        scene, MixerOutput::BtSpeaker,
        outputAt(payload, kSceneSpeakerOffset, mixer::kUnityChannel));
    std::size_t at = kSceneOutputsOffset;
    for (const MixerOutput output : kStoredLevelledOutputs) {
        if (!next) {
            return std::nullopt;
        }
        next = withStored(*next, output,
                          outputAt(payload, at + kStoredLevelBytes,
                                   gainAt(payload, at)));
        at += kStoredOutputBytes;
    }
    return next;
}

/// The scene of a whole payload, or Corrupt.
// uses-cert: stamp GOLD 82DA-9FD2-9910-FBCB
std::expected<std::optional<MixScene>, RecordError> sceneOf(Bytes payload)
{
    if (payload.empty()) {
        return std::nullopt;
    }
    if (payload.size() != kScenePayloadBytes) {
        return std::unexpected(RecordError::Corrupt);
    }
    const auto scene =
        withInputs(mixer::factoryScene(mixer::FactoryScene::Radio), payload)
            .and_then([payload](const MixScene& inputs) {
                return withOutputs(inputs, payload);
            });
    if (!scene) {
        return std::unexpected(RecordError::Corrupt);
    }
    return scene;
}

}  // namespace

// uses-cert: stamp GOLD B9EA-0895-88D5-553E
std::vector<std::uint8_t> SceneRecord::encode(const mixer::MixScene& scene)
{
    Record record = openRecord(RecordKind::Scene);
    for (const MixerInput input : kStoredInputs) {
        appendGain(record, scene.input(input).level);
    }
    appendSwitches(record, scene.output(MixerOutput::BtSpeaker));
    for (const MixerOutput output : kStoredLevelledOutputs) {
        appendGain(record, scene.output(output).level);
        appendSwitches(record, scene.output(output));
    }
    return sealedRecord(record);
}

// uses-cert: stamp GOLD 4A06-6DF9-6E19-A5F5
std::vector<std::uint8_t> SceneRecord::empty()
{
    return sealedRecord(openRecord(RecordKind::Scene));
}

std::expected<std::optional<mixer::MixScene>, RecordError>
// uses-cert: stamp GOLD 6FB4-86B1-BF1A-FC0E
SceneRecord::decode(std::span<const std::uint8_t> bytes)
{
    return payloadOf(bytes, RecordKind::Scene).and_then(sceneOf);
}

}  // namespace dsp
