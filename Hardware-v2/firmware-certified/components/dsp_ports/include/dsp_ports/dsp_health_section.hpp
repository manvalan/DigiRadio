// uses-cert: stamp-file GOLD EAF4-1893-129D-40BB
/// @file
/// Health member of the DSP.
#pragma once

#include <atomic>
#include <optional>

#include "boot/health_section.hpp"
#include "dsp/audio_snapshot.hpp"

namespace dsp_ports {

/// Tells which stored input the start keeps closed, if any. It reads the
/// published sound only, never the bus. Empty until bound: the card is
/// built before the DSP side.
// uses-cert: stamp GOLD A3A1-0706-0F22-AFE8
class DspHealthSection final : public boot::IHealthSection {
public:
    /// The snapshot must outlive the section. Bound once, read from any
    /// task.
    void bind(const dsp::AudioSnapshot& snapshot) noexcept;

    /// "dsp".
    [[nodiscard]] boot::SectionName name() const override;

    /// {} or {"withheld_input":name of the input}.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    std::atomic<const dsp::AudioSnapshot*> snapshot_{nullptr};
};

}  // namespace dsp_ports
