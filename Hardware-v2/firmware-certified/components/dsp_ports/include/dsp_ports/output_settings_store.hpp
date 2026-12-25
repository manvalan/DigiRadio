// uses-cert: stamp-file GOLD E225-8E23-23AA-B27E
/// @file
/// Correction and delay of each output, one record each.
#pragma once

#include <cstdint>

#include "core/bounded.hpp"
#include "dsp/mixer_types.hpp"
#include "dsp/output_record.hpp"
#include "dsp_ports/slot_store.hpp"
#include "dsp_ports/sound_store_constants.hpp"

namespace dsp_ports {

/// An output by its place in dsp::MixerOutput.
// uses-cert: stamp GOLD 81F7-9DAF-0852-8A73
struct OutputPlaceRange {
    static constexpr std::uint8_t kMin = 0;
    static constexpr std::uint8_t kMax = dsp::kMixerStripCount - 1;
};

// uses-cert: stamp GOLD 6123-D04E-8505-DC13
struct OutputSlotFormat {
    using Value = dsp::OutputSettings;
    using Slot = core::Bounded<std::uint8_t, OutputPlaceRange>;
    using Record = dsp::OutputRecord;
    static constexpr const auto& kKeys = kOutputKeys;
    static constexpr std::uint8_t kFirstSlot = OutputPlaceRange::kMin;
};

/// Written only when the app asks a correction or a delay.
using OutputSettingsStore = SlotStore<OutputSlotFormat>;

/// The place of an output in the store.
// uses-cert: stamp GOLD F1A1-239D-2F39-EE48
[[nodiscard]] inline OutputSlotFormat::Slot placeOf(dsp::MixerOutput output)
{
    return *OutputSlotFormat::Slot::make(static_cast<std::uint8_t>(output));
}

}  // namespace dsp_ports
