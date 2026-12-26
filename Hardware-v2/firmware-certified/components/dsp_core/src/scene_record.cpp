// uses-cert: stamp-file GOLD ACC5-EF93-971B-2E85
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
// uses-cert: stamp GOLD C446-5785-CF09-76A3
std::expected<std::optional<MixScene>, RecordError> sceneOf(Bytes payload)
{
    if (payload.empty()) {
        return std::nullopt;
    }
    const auto scene = SceneRecord::fromPayload(payload);
    if (!scene) {
        return std::unexpected(RecordError::Corrupt);
    }
    return scene;
}

}  // namespace

// uses-cert: stamp GOLD 2B38-C251-6BE6-F821
std::vector<std::uint8_t> SceneRecord::encode(const mixer::MixScene& scene)
{
    Record record = openRecord(SoundRecordKind::Scene);
    appendPayload(record, scene);
    return sealedRecord(record);
}

// uses-cert: stamp GOLD 93CC-06C3-2667-D90F
void SceneRecord::appendPayload(std::vector<std::uint8_t>& out,
                                const mixer::MixScene& scene)
{
    for (const MixerInput input : kStoredInputs) {
        appendGain(out, scene.input(input).level);
    }
    appendSwitches(out, scene.output(MixerOutput::BtSpeaker));
    for (const MixerOutput output : kStoredLevelledOutputs) {
        appendGain(out, scene.output(output).level);
        appendSwitches(out, scene.output(output));
    }
}

// uses-cert: stamp GOLD 9E2E-D774-7C0F-26FC
std::optional<mixer::MixScene> SceneRecord::fromPayload(
    std::span<const std::uint8_t> payload)
{
    if (payload.size() != kScenePayloadBytes) {
        return std::nullopt;
    }
    return withInputs(mixer::factoryScene(mixer::FactoryScene::Radio),
                      payload)
        .and_then([payload](const MixScene& inputs) {
            return withOutputs(inputs, payload);
        });
}

// uses-cert: stamp GOLD 2650-7734-C5F1-F68F
std::vector<std::uint8_t> SceneRecord::empty()
{
    return sealedRecord(openRecord(SoundRecordKind::Scene));
}

std::expected<std::optional<mixer::MixScene>, RecordError>
// uses-cert: stamp GOLD 4AF7-9E5D-C70B-6A7B
SceneRecord::decode(std::span<const std::uint8_t> bytes)
{
    return payloadOf(bytes, SoundRecordKind::Scene).and_then(sceneOf);
}

}  // namespace dsp
