// uses-cert: stamp-file GOLD CCB9-84CE-E781-297E
/// @file
/// Health member of the DSP.
#pragma once

#include <atomic>
#include <optional>

#include "boot/health_section.hpp"
#include "dsp/audio_snapshot.hpp"

namespace dsp_ports {

/// Tells what the start holds back, if anything: a stored input, or the
/// whole scene. It reads the published sound only, never the bus. Empty
/// until bound: the card is built before the DSP side.
// uses-cert: stamp GOLD 3F76-234F-15AF-475C
class DspHealthSection final : public boot::IHealthSection {
public:
    /// The snapshot must outlive the section. Bound once, read from any
    /// task.
    void bind(const dsp::AudioSnapshot& snapshot) noexcept;

    /// "dsp".
    [[nodiscard]] boot::SectionName name() const override;

    /// {}, {"withheld_input":name of the input} or
    /// {"start":"scene_refused"}.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    std::atomic<const dsp::AudioSnapshot*> snapshot_{nullptr};
};

}  // namespace dsp_ports
