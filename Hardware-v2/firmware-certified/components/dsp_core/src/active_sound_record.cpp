// uses-cert: stamp-file GOLD 6EF2-0794-8167-5EBC
/// @file
/// Byte layout of the stored active state.

#include "dsp/active_sound_record.hpp"

#include <optional>
#include <variant>

#include "dsp/active_sound_record_constants.hpp"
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

/// The state of a whole payload, or Corrupt.
// uses-cert: stamp GOLD EAC1-601D-1861-1ECC
std::expected<ActiveSoundState, RecordError> stateOf(Bytes payload)
{
    if (payload.size() != kActivePayloadBytes) {
        return std::unexpected(RecordError::Corrupt);
    }
    const auto scene = nameAt<mixer::FactoryScene, mixer::UserSceneSlot>(
        payload.subspan(kActiveSceneOffset), kStoredFactoryScenes);
    const auto preset = nameAt<FactoryPreset, UserPresetSlot>(
        payload.subspan(kActivePresetOffset), kStoredFactoryPresets);
    const auto optical =
        choiceAt(kStoredPowers, payload[kActiveOpticalOffset]);
    if (!scene || !preset || !optical) {
        return std::unexpected(RecordError::Corrupt);
    }
    return ActiveSoundState{*scene, *preset, *optical};
}

}  // namespace

// uses-cert: stamp GOLD 3638-4EFD-70D9-A483
std::vector<std::uint8_t> ActiveSoundRecord::encode(
    const ActiveSoundState& state)
{
    Record record = openRecord(RecordKind::ActiveSound);
    appendName(record, state.scene, kStoredFactoryScenes);
    appendName(record, state.preset, kStoredFactoryPresets);
    record.push_back(byteOf(kStoredPowers, state.optical));
    return sealedRecord(record);
}

// uses-cert: stamp GOLD FEF6-CC94-9623-BBC1
std::expected<ActiveSoundState, RecordError> ActiveSoundRecord::decode(
    std::span<const std::uint8_t> bytes)
{
    return payloadOf(bytes, RecordKind::ActiveSound).and_then(stateOf);
}

}  // namespace dsp
