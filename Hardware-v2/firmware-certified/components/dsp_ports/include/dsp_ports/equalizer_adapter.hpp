// uses-cert: stamp-file GOLD D0F5-1EC9-1BAF-CBFA
/// @file
/// The v6 equalizer of the HTTP layer over the DSP task and the preset
/// slots.
#pragma once

#include "api/equalizer.hpp"
#include "dsp_ports/eq_preset_store.hpp"
#include "dsp_ports/sound_desk_call.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD 6D3D-BAE9-A382-2C09
class EqualizerAdapter final : public api::IEqualizer {
public:
    /// Both must outlive the adapter.
    // uses-cert: stamp GOLD 9AD8-F2DD-7BCD-94EC
    EqualizerAdapter(const DeskLink& desk, EqPresetStore& presets) noexcept
        : desk_(desk), presets_(presets) {}

    [[nodiscard]] api::EqualizerView view() const override;
    [[nodiscard]] Answer recall(const dsp::PresetId& preset) override;
    [[nodiscard]] Answer shape(const dsp::EqCurve& curve) override;
    [[nodiscard]] Answer save(
        dsp::UserPresetSlot slot, const dsp::PresetName& name) override;
    [[nodiscard]] Answer clear(dsp::UserPresetSlot slot) override;

private:
    [[nodiscard]] std::expected<dsp::EqCurve, api::SoundRefusal> curveOf(
        const dsp::PresetId& preset) const;
    [[nodiscard]] Answer play(
        const dsp::EqCurve& curve, std::optional<dsp::PresetId> preset);

    DeskLink desk_;
    EqPresetStore& presets_;
};

}  // namespace dsp_ports
