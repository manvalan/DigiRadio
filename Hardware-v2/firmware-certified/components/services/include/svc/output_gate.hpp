// uses-cert: stamp-file GOLD 1BB2-D02D-9701-7BB4
/// @file
/// The mute of the audio output, and what can be heard because of it.
#pragma once

#include <cstdint>
#include <expected>

#include "svc/source_ports.hpp"

namespace svc {

/// Whether the output may still be muted by a switch that failed half way.
enum class OutputSound : std::uint8_t { Audible, MaybeMuted };

/// The one owner of the mute port: it remembers whether the output may be
/// muted, so that a failed unmute is never forgotten.
// uses-cert: stamp GOLD 789F-48D7-4915-7D28
class OutputGate {
public:
    /// Starts audible. The mute must outlive this.
    // uses-cert: stamp GOLD 33E8-1FBC-790D-49CE
    explicit OutputGate(IMute& mute) : mute_(mute) {}

    /// Mutes; from here on the output may be muted, whatever the answer.
    [[nodiscard]] std::expected<void, SourceError> close();

    /// Unmutes.
    [[nodiscard]] std::expected<void, SourceError> open();

    /// Unmutes only an output that may have been left muted.
    [[nodiscard]] std::expected<void, SourceError> openIfLeftMuted();

private:
    IMute& mute_;
    OutputSound sound_{OutputSound::Audible};
};

}  // namespace svc
