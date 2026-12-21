// uses-cert: stamp-file GOLD E883-76E6-A197-6A87
/// @file
/// Change of the audio source, silent and only with the analog supply on.
#pragma once

#include <expected>

#include "svc/audio_source.hpp"
#include "svc/output_gate.hpp"
#include "svc/source_ports.hpp"

namespace svc {

/// Keeps the current source and changes it through the ports.
// uses-cert: stamp GOLD B881-9FDA-B281-BB03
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

    SourcePorts ports_;
    OutputGate gate_;
    AudioSource current_;
};

}  // namespace svc
