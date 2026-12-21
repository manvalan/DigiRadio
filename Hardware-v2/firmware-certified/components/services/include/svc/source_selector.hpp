// uses-cert: stamp-file GOLD B837-8BD6-A042-C47E
/// @file
/// Change of the audio source, silent and only with the analog supply on.
#pragma once

#include "svc/audio_source.hpp"
#include "svc/source_ports.hpp"

namespace svc {

/// Keeps the current source and changes it through the ports.
// uses-cert: stamp GOLD 20FF-6C64-AC3C-566A
class SourceSelector {
public:
    /// Starts on the source already routed. The ports must outlive this.
    SourceSelector(ISourceRoute& route, IMute& mute,
                   const IAnalogStatus& analog, AudioSource initial);

    /// The source routed to the output.
    [[nodiscard]] AudioSource current() const noexcept;

private:
    ISourceRoute& route_;
    IMute& mute_;
    const IAnalogStatus& analog_;
    AudioSource current_;
};

}  // namespace svc
