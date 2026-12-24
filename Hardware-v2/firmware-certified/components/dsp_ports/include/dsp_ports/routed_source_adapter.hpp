// uses-cert: stamp-file GOLD 94B8-AB25-61F7-2C0F
/// @file
/// The routed input, read from the status the DSP task publishes.
#pragma once

#include <expected>

#include "dsp/audio_snapshot.hpp"
#include "dsp_ports/routed_source.hpp"

namespace dsp_ports {

/// Routed source over the snapshot. It never touches the bus and sends no
/// command; it may be asked from any task.
// uses-cert: stamp GOLD 0009-3E03-1F5C-D951
class RoutedSourceAdapter final : public IRoutedSource {
public:
    /// The snapshot of the DSP task must outlive the adapter.
    // uses-cert: stamp GOLD 4DB3-AD69-C943-CA37
    explicit RoutedSourceAdapter(const dsp::AudioSnapshot& snapshot) noexcept
        : snapshot_(snapshot) {}

    /// The input of the status published last.
    [[nodiscard]] std::expected<RoutedInput, svc::SourceError> routedInput()
        const override;

private:
    const dsp::AudioSnapshot& snapshot_;
};

}  // namespace dsp_ports
