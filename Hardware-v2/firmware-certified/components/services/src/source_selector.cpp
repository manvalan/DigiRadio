// uses-cert: stamp-file GOLD 505A-0922-3F71-F279
/// @file
/// Change of the audio source.

#include "svc/source_selector.hpp"

namespace svc {

// uses-cert: stamp GOLD 8859-1F69-511B-C598
SourceSelector::SourceSelector(ISourceRoute& route, IMute& mute,
                               const IAnalogStatus& analog,
                               AudioSource initial)
    : route_(route), mute_(mute), analog_(analog), current_(initial)
{
}

// uses-cert: stamp GOLD 469C-BDA9-3A0D-BD19
AudioSource SourceSelector::current() const noexcept { return current_; }

}  // namespace svc
