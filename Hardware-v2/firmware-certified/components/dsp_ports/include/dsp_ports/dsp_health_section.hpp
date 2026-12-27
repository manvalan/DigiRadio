// uses-cert: stamp-file GOLD 5ABA-6BFB-FBCA-B1BA
/// @file
/// Health member of the DSP.
#pragma once

#include <atomic>
#include <optional>

#include "boot/health_section.hpp"
#include "dsp/audio_snapshot.hpp"

namespace dsp_ports {

/// Tells the longest time of each kind of command, and what the start holds
/// back, if anything: a stored input, or the whole scene. It reads the
/// published snapshot only, never the bus. Empty until bound: the card is
/// built before the DSP side.
// uses-cert: stamp GOLD 5D85-D2CF-092A-625A
class DspHealthSection final : public boot::IHealthSection {
public:
    /// The snapshot must outlive the section. Bound once, read from any
    /// task.
    void bind(const dsp::AudioSnapshot& snapshot) noexcept;

    /// "dsp".
    [[nodiscard]] boot::SectionName name() const override;

    /// {} until bound; then {"longest_ms":{key:ms, ...}}, followed by
    /// "withheld_input":name of the input or "start":"scene_refused" while
    /// the start holds something back.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    std::atomic<const dsp::AudioSnapshot*> snapshot_{nullptr};
};

}  // namespace dsp_ports
