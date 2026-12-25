// uses-cert: stamp-file GOLD D5F8-93B0-101C-03BA
/// @file
/// The presets the user saves, one key per slot.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "dsp/eq_preset.hpp"
#include "dsp/preset_book.hpp"
#include "dsp/preset_record.hpp"
#include "dsp_ports/slot_store.hpp"
#include "dsp_ports/sound_store_constants.hpp"

namespace dsp_ports {

/// How the preset slots are stored.
// uses-cert: stamp GOLD ED56-2AE8-642A-7D0E
struct PresetSlotFormat {
    /// What a slot holds.
    using Value = dsp::EqPreset;
    /// Its number.
    using Slot = dsp::UserPresetSlot;
    /// Its bytes.
    using Record = dsp::PresetRecord;
    /// The key of every slot.
    static constexpr const auto& kKeys = kEqPresetKeys;
    /// The number of the first slot.
    static constexpr std::uint8_t kFirstSlot = dsp::UserPresetSlotRange::kMin;
};

/// The user's presets.
// uses-cert: stamp GOLD C0F7-5497-904B-9905
class EqPresetStore {
public:
    using Slot = dsp::UserPresetSlot;

    /// Works on that store, which must outlive this one.
    // uses-cert: stamp GOLD 28A2-EBA3-5443-A359
    explicit EqPresetStore(svc::IKeyValueStore& store) : slots_(store) {}

    /// The preset of the slot, or nothing when it is empty or corrupt.
    [[nodiscard]] std::expected<std::optional<dsp::EqPreset>, SlotError>
    load(Slot slot);

    /// Writes the preset in the slot.
    [[nodiscard]] std::expected<void, SlotError> save(
        Slot slot, const dsp::EqPreset& preset);

    /// Empties the slot.
    [[nodiscard]] std::expected<void, SlotError> clear(Slot slot);

    /// What the slot held when last read or written.
    [[nodiscard]] StoredCondition condition(Slot slot) const;

    /// Reads every slot; see SlotStore::survey.
    void survey();

    /// The worst condition among the slots.
    [[nodiscard]] StoredCondition worst() const;

    /// A book with the preset of every slot that could be read; the
    /// condition of each slot says what happened to the others.
    [[nodiscard]] dsp::PresetBook loadAll();

private:
    SlotStore<PresetSlotFormat> slots_;
};

}  // namespace dsp_ports
