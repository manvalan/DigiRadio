// uses-cert: stamp-file GOLD 7040-5ABF-2815-1260
/// @file
/// Change of the audio source, silent and only with the analog supply on.
#pragma once

#include <expected>

#include "svc/audio_source.hpp"
#include "svc/source_ports.hpp"

namespace svc {

/// Keeps the current source and changes it through the ports.
// uses-cert: stamp GOLD 3603-E7D5-3878-1D50
class SourceSelector {
public:
    /// Starts on the source already routed. The ports must outlive this.
    SourceSelector(ISourceRoute& route, IMute& mute,
                   const IAnalogStatus& analog, AudioSource initial);

    /// Changes the source; refuses while the analog supply is off.
    [[nodiscard]] std::expected<void, SourceError> select(AudioSource source);

    /// The source routed to the output.
    [[nodiscard]] AudioSource current() const noexcept;

private:
    /// Routes the source between mute and unmute.
    [[nodiscard]] std::expected<void, SourceError> switchMuted(
        AudioSource source);

    ISourceRoute& route_;
    IMute& mute_;
    const IAnalogStatus& analog_;
    AudioSource current_;
};

}  // namespace svc
