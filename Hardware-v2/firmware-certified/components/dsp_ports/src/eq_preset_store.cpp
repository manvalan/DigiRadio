// uses-cert: stamp-file GOLD 0230-A872-6AC3-6270
/// @file
/// The user's presets over the slots.

#include "dsp_ports/eq_preset_store.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD C583-24FC-61A6-A35B
std::expected<std::optional<dsp::EqPreset>, SlotError> EqPresetStore::load(
    Slot slot)
{
    return slots_.load(slot);
}

// uses-cert: stamp GOLD AD79-1398-57FD-4701
std::expected<void, SlotError> EqPresetStore::save(
    Slot slot, const dsp::EqPreset& preset)
{
    return slots_.save(slot, preset);
}

// uses-cert: stamp GOLD 23DC-EE48-F144-FC52
std::expected<void, SlotError> EqPresetStore::clear(Slot slot)
{
    return slots_.clear(slot);
}

// uses-cert: stamp GOLD C621-2988-EC5F-837D
StoredCondition EqPresetStore::condition(Slot slot) const
{
    return slots_.condition(slot);
}

// uses-cert: stamp GOLD 52AB-D860-3F25-F52C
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
