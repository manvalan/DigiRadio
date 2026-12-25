// uses-cert: stamp-file GOLD 5B8E-B178-C1ED-E055
/// @file
/// The user's presets over the slots.

#include "dsp_ports/eq_preset_store.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD 760C-18CA-64AD-D426
std::expected<std::optional<dsp::EqPreset>, SlotError> EqPresetStore::load(
    Slot slot)
{
    return slots_.load(slot);
}

// uses-cert: stamp GOLD 3497-3B99-C881-EDAB
std::expected<void, SlotError> EqPresetStore::save(
    Slot slot, const dsp::EqPreset& preset)
{
    return slots_.save(slot, preset);
}

// uses-cert: stamp GOLD ED3B-8797-6A47-8281
std::expected<void, SlotError> EqPresetStore::clear(Slot slot)
{
    return slots_.clear(slot);
}

// uses-cert: stamp GOLD 96F2-BF2A-32D8-869D
StoredCondition EqPresetStore::condition(Slot slot) const
{
    return slots_.condition(slot);
}

// uses-cert: stamp GOLD 0186-4EE2-4B4C-1C4C
void EqPresetStore::survey()
{
    slots_.survey();
}

// uses-cert: stamp GOLD 1E26-FAFB-9355-D90E
StoredCondition EqPresetStore::worst() const
{
    return slots_.worst();
}

// uses-cert: stamp GOLD 4C16-C5E8-A7AF-D7CB
dsp::PresetBook EqPresetStore::loadAll()
{
    dsp::PresetBook book;
    for (std::uint8_t number = dsp::UserPresetSlotRange::kMin;
         number <= dsp::UserPresetSlotRange::kMax; ++number) {
        const Slot slot = *Slot::make(number);
        const auto preset = slots_.load(slot);
        if (preset && *preset) {
            // A user slot is never read only, so the book takes it.
            static_cast<void>(book.store(slot, **preset));
        }
    }
    return book;
}

}  // namespace dsp_ports
