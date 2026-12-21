// uses-cert: stamp-file GOLD 6B9B-9EC1-833B-ACFE
/// @file
/// Change of the audio source, silent and only with the analog supply on.
#pragma once

#include <expected>

#include "svc/audio_source.hpp"
#include "svc/source_ports.hpp"

namespace svc {

/// Keeps the current source and changes it through the ports.
// uses-cert: stamp GOLD 56EE-ACCB-D578-7448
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
    /// Routes the source on a muted output, then unmutes.
    [[nodiscard]] std::expected<void, SourceError> switchMuted(
        AudioSource source);

    ISourceRoute& route_;
    IMute& mute_;
    const IAnalogStatus& analog_;
    AudioSource current_;
};

}  // namespace svc
