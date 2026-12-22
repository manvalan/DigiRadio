// uses-cert: stamp-file GOLD D35F-0F9F-2523-21D6
/// @file
/// The routed input, read from the status the DSP task publishes.
#pragma once

#include <expected>

#include "dsp/audio_snapshot.hpp"
#include "dsp_ports/routed_source.hpp"

namespace dsp_ports {

/// Routed source over the snapshot. It never touches the bus and sends no
/// command; it may be asked from any task.
// uses-cert: stamp GOLD 11DE-3849-4DC6-A43B
class RoutedSourceAdapter final : public IRoutedSource {
public:
    /// The snapshot of the DSP task must outlive the adapter.
    // uses-cert: stamp GOLD 3936-1097-5CD6-27F6
    explicit RoutedSourceAdapter(const dsp::AudioSnapshot& snapshot) noexcept
        : snapshot_(snapshot) {}

    /// The input of the status published last.
    [[nodiscard]] std::expected<RoutedInput, svc::SourceError> routedInput()
        const override;

private:
    const dsp::AudioSnapshot& snapshot_;
};

}  // namespace dsp_ports
