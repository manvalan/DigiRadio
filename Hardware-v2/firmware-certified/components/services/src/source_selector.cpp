// uses-cert: stamp-file GOLD F529-B9D8-32E9-07F2
/// @file
/// Change of the audio source.

#include "svc/source_selector.hpp"

namespace svc {

// uses-cert: stamp GOLD D406-874B-46B2-2D65
SourceSelector::SourceSelector(ISourceRoute& route, IMute& mute,
                               const IAnalogStatus& analog,
                               AudioSource initial)
    : route_(route), mute_(mute), analog_(analog), current_(initial)
{
}

// uses-cert: stamp GOLD 9CAD-6F23-F5DE-41B6
std::expected<void, SourceError> SourceSelector::select(AudioSource source)
{
    if (!analog_.analogOn()) {
        return std::unexpected(SourceError::AnalogOff);
    }
    return {};
}

// uses-cert: stamp GOLD 3AE3-74BC-7C28-58CF
AudioSource SourceSelector::current() const noexcept { return current_; }

}  // namespace svc
