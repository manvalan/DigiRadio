// uses-cert: stamp-file GOLD C7A8-38F5-FB6B-BBEC
/// @file
/// Change of the audio source.

#include "svc/source_selector.hpp"

namespace svc {

// uses-cert: stamp GOLD 28C1-6150-D4B1-2BFD
SourceSelector::SourceSelector(ISourceRoute& route, IMute& mute,
                               const IAnalogStatus& analog,
                               AudioSource initial)
    : route_(route), mute_(mute), analog_(analog), current_(initial)
{
}

// uses-cert: stamp GOLD 1360-2CA3-C72F-3F70
std::expected<void, SourceError> SourceSelector::select(AudioSource source)
{
    if (!analog_.analogOn()) {
        return std::unexpected(SourceError::AnalogOff);
    }
    if (source == current_) {
        return {};
    }
    return switchMuted(source);
}

// uses-cert: stamp GOLD A18D-9735-2206-2D5E
AudioSource SourceSelector::current() const noexcept { return current_; }

// uses-cert: stamp GOLD 5F5E-A6B5-7806-EFA8
std::expected<void, SourceError> SourceSelector::switchMuted(
    AudioSource source)
{
    static_cast<void>(mute_.mute());
    static_cast<void>(route_.route(source));
    static_cast<void>(mute_.unmute());
    current_ = source;
    return {};
}

}  // namespace svc
