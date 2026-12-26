// uses-cert: stamp-file GOLD 67C9-B8A1-1246-F566
/// @file
/// Byte layout of the stored active state.

#include "dsp/active_sound_record.hpp"

#include <optional>
#include <variant>

#include "dsp/active_sound_record_constants.hpp"
#include "dsp/preset_record.hpp"
#include "dsp/preset_record_constants.hpp"
#include "dsp/scene_record.hpp"
#include "dsp/scene_record_constants.hpp"

namespace dsp {

namespace {

using Bytes = std::span<const std::uint8_t>;
using Record = std::vector<std::uint8_t>;

/// Appends the kind of a name and its value: a place in the factory table,
/// or the slot of the user.
template <typename Factory, typename Slot, std::size_t N>
// uses-cert: stamp GOLD 6BCE-BA8B-34A4-EBCB
void appendName(Record& out, const std::variant<Factory, Slot>& name,
                const std::array<Factory, N>& factories)
{
    const auto* slot = std::get_if<Slot>(&name);
    if (slot == nullptr) {
        out.push_back(static_cast<std::uint8_t>(StoredNameKind::Factory));
        out.push_back(byteOf(factories, *std::get_if<Factory>(&name)));
        return;
    }
    out.push_back(static_cast<std::uint8_t>(StoredNameKind::User));
    out.push_back(slot->value());
}

/// The stored name, if its kind and value exist.
template <typename Factory, typename Slot, std::size_t N>
// uses-cert: stamp GOLD 597F-4BD6-FEF6-CC9C
std::optional<std::variant<Factory, Slot>> nameAt(
    Bytes name, const std::array<Factory, N>& factories)
{
    const std::uint8_t kind = name[kStoredNameKindOffset];
    const std::uint8_t value = name[kStoredNameValueOffset];
    if (kind == static_cast<std::uint8_t>(StoredNameKind::Factory)) {
        return choiceAt(factories, value);
    }
    const auto slot = Slot::make(value);
    if (kind != static_cast<std::uint8_t>(StoredNameKind::User) || !slot) {
        return std::nullopt;
    }
    return *slot;
}

/// Appends the kind of a custom form, which has no value.
// uses-cert: stamp GOLD FDEB-36C0-B681-DE7F
void appendCustomKind(Record& out)
{
    out.push_back(static_cast<std::uint8_t>(StoredNameKind::Custom));
    out.push_back(0);
}

/// Appends the name of the scene, or that it is a custom one.
// uses-cert: stamp GOLD 5B88-5B7C-B895-2E41
void appendSceneName(Record& out, const ActiveScene& scene)
{
    if (const auto* name = std::get_if<mixer::SceneId>(&scene)) {
        appendName(out, *name, kStoredFactoryScenes);
        return;
    }
    appendCustomKind(out);
}

/// Appends the name of the curve, or that it is a custom one.
// uses-cert: stamp GOLD C5CD-30BE-A49D-9FFE
void appendCurveName(Record& out, const ActiveCurve& curve)
{
    if (const auto* name = std::get_if<PresetId>(&curve)) {
        appendName(out, *name, kStoredFactoryPresets);
        return;
    }
    appendCustomKind(out);
}

/// Appends the custom forms the state has, the scene first.
// uses-cert: stamp GOLD 36CE-F3BB-31FB-9921
void appendCustomForms(Record& out, const ActiveSoundState& state)
{
    if (const auto* custom = std::get_if<CustomScene>(&state.scene)) {
        SceneRecord::appendPayload(out, custom->scene());
    }
    if (const auto* curve = std::get_if<EqCurve>(&state.curve)) {
        PresetRecord::appendBands(out, *curve);
    }
}

/// Whether the stored kind says that the thing itself follows.
// uses-cert: stamp GOLD 9C07-499D-638B-5F99
bool isCustom(Bytes name)
{
    return name[kStoredNameKindOffset] ==
           static_cast<std::uint8_t>(StoredNameKind::Custom);
}

/// The payload cut in its parts; a custom form not there is empty.
// uses-cert: stamp GOLD ECD2-EDF5-E483-4159
struct Parts {
    Bytes head;
    Bytes scene;
    Bytes curve;
};

/// The parts, if the length is the one the kinds ask for.
// uses-cert: stamp GOLD C349-EF98-A4DA-FE44
std::optional<Parts> partsOf(Bytes payload)
{
    if (payload.size() < kActiveHeadBytes) {
        return std::nullopt;
    }
    const std::size_t scene =
        isCustom(payload.subspan(kActiveSceneOffset)) ? kScenePayloadBytes
                                                      : 0;
    const std::size_t curve =
        isCustom(payload.subspan(kActivePresetOffset)) ? kStoredCurveBytes
                                                       : 0;
    if (payload.size() != kActiveHeadBytes + scene + curve) {
        return std::nullopt;
    }
    return Parts{payload.first(kActiveHeadBytes),
                 payload.subspan(kActiveHeadBytes, scene),
                 payload.subspan(kActiveHeadBytes + scene)};
}

/// The stored scene, by name or whole, if it is valid.
// uses-cert: stamp GOLD 6903-EE1E-DE2D-B0A2
std::optional<ActiveScene> sceneAt(Bytes name, Bytes custom)
{
    if (!isCustom(name)) {
        return nameAt<mixer::FactoryScene, mixer::UserSceneSlot>(
            name, kStoredFactoryScenes);
    }
    const auto scene = SceneRecord::fromPayload(custom);
    if (name[kStoredNameValueOffset] != 0 || !scene) {
        return std::nullopt;
    }
    return CustomScene::of(*scene);
}

/// The stored curve, by name or whole, if it is valid.
// uses-cert: stamp GOLD AC3B-64A0-787B-AAD2
std::optional<ActiveCurve> curveAt(Bytes name, Bytes custom)
{
    if (!isCustom(name)) {
        return nameAt<FactoryPreset, UserPresetSlot>(name,
                                                     kStoredFactoryPresets);
    }
    const auto curve = PresetRecord::fromBands(custom);
    if (name[kStoredNameValueOffset] != 0 || !curve) {
        return std::nullopt;
    }
    return *curve;
}

/// The state of the parts, if every value is valid.
// uses-cert: stamp GOLD 27C7-8CDD-8D73-D741
std::optional<ActiveSoundState> stateOf(const Parts& parts)
{
    const auto scene =
        sceneAt(parts.head.subspan(kActiveSceneOffset), parts.scene);
    const auto curve =
        curveAt(parts.head.subspan(kActivePresetOffset), parts.curve);
    const auto optical =
        choiceAt(kStoredPowers, parts.head[kActiveOpticalOffset]);
    if (!scene || !curve || !optical) {
        return std::nullopt;
    }
    return ActiveSoundState{*scene, *curve, *optical};
}

/// The state of a whole payload of that version, or Corrupt.
// uses-cert: stamp GOLD 5402-7479-E376-A72C
std::expected<ActiveSoundState, RecordError> stateIn(Bytes payload,
                                                     std::uint8_t version)
{
    // The first version had no custom form.
    const bool tooLong = version == kOldestRecordVersion &&
                         payload.size() != kActiveHeadBytes;
    const auto parts = partsOf(payload);
    const auto state =
        parts && !tooLong ? stateOf(*parts) : std::nullopt;
    if (!state) {
        return std::unexpected(RecordError::Corrupt);
    }
    return *state;
}

}  // namespace

// uses-cert: stamp GOLD D55A-B22C-9717-2B18
std::vector<std::uint8_t> ActiveSoundRecord::encode(
    const ActiveSoundState& state)
{
    Record record = openRecord(SoundRecordKind::ActiveSound);
    appendSceneName(record, state.scene);
    appendCurveName(record, state.curve);
    record.push_back(byteOf(kStoredPowers, state.optical));
    appendCustomForms(record, state);
    return sealedRecord(record);
}

// uses-cert: stamp GOLD 2665-BF39-63BB-7D6A
std::expected<ActiveSoundState, RecordError> ActiveSoundRecord::decode(
    std::span<const std::uint8_t> bytes)
{
    return payloadOf(bytes, SoundRecordKind::ActiveSound)
        .and_then([bytes](Bytes payload) {
            return stateIn(payload, bytes[kRecordVersionOffset]);
        });
}

}  // namespace dsp
