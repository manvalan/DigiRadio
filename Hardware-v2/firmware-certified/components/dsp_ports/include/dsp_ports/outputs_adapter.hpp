// uses-cert: stamp-file GOLD B25A-0C01-1DCA-696E
/// @file
/// What each output has of its own, over the DSP task and its records.
#pragma once

#include "api/outputs.hpp"
#include "dsp_ports/output_settings_store.hpp"
#include "dsp_ports/sound_desk_call.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD 9F77-425C-75DF-3584
class OutputsAdapter final : public api::IOutputs {
public:
    /// Both must outlive the adapter.
    // uses-cert: stamp GOLD 44A0-47D8-3F10-8E22
    OutputsAdapter(
        const DeskLink& desk, OutputSettingsStore& settings) noexcept
        : desk_(desk), settings_(settings) {}

    [[nodiscard]] api::OutputView view(
        dsp::MixerOutput output) const override;

    /// Correction and delay first, the power last: what opens comes when
    /// the rest is done. A step that fails puts the ones before back.
    [[nodiscard]] Answer apply(
        dsp::MixerOutput output, const api::OutputChange& change) override;

private:
    [[nodiscard]] dsp::OutputSettings kept(dsp::MixerOutput output) const;
    [[nodiscard]] Answer correct(const dsp::SpeakerCorrection& words);
    [[nodiscard]] Answer delayBy(std::chrono::milliseconds time);
    [[nodiscard]] Answer load(const api::OutputChange& change);
    [[nodiscard]] Answer power(
        dsp::MixerOutput output, const api::OutputChange& change);
    [[nodiscard]] Answer keep(
        dsp::MixerOutput output, const api::OutputChange& change);
    void putBack(dsp::MixerOutput output, const dsp::OutputSettings& was);

    DeskLink desk_;
    OutputSettingsStore& settings_;
};

}  // namespace dsp_ports
