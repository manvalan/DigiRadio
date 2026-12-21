// uses-cert: stamp-file GOLD 5F45-053B-301E-453D
/// @file
/// Change of the audio source, silent and only with the analog supply on.
#pragma once

#include <cstdint>
#include <expected>

#include "svc/audio_source.hpp"
#include "svc/source_ports.hpp"

namespace svc {

/// Whether the output may still be muted by a switch that failed half way.
enum class OutputSound : std::uint8_t { Audible, MaybeMuted };

/// Keeps the current source and changes it through the ports.
// uses-cert: stamp GOLD D0D5-D1B5-8769-DB5A
class SourceSelector {
public:
    /// Starts on the source already routed. The ports must outlive this.
    SourceSelector(SourcePorts ports, AudioSource initial);

    /// Changes the source; refuses while the analog supply is off.
    [[nodiscard]] std::expected<void, SourceError> select(AudioSource source);

    /// The source routed to the output.
    [[nodiscard]] AudioSource current() const noexcept;

private:
    /// Routes the source on a muted output, then unmutes.
    [[nodiscard]] std::expected<void, SourceError> switchMuted(
        AudioSource source);

    /// Unmutes an output left muted by an earlier failure.
    [[nodiscard]] std::expected<void, SourceError> unmuteIfLeftMuted();

    SourcePorts ports_;
    AudioSource current_;
    OutputSound output_{OutputSound::Audible};
};

}  // namespace svc
