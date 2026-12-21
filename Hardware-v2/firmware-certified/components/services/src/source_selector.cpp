// uses-cert: stamp-file GOLD D83A-522A-F673-BA84
/// @file
/// Change of the audio source.

#include "svc/source_selector.hpp"

namespace svc {

// uses-cert: stamp GOLD ECF8-8343-4F7E-37AB
SourceSelector::SourceSelector(ISourceRoute& route, IMute& mute,
                               const IAnalogStatus& analog,
                               AudioSource initial)
    : route_(route), mute_(mute), analog_(analog), current_(initial)
{
}

// uses-cert: stamp GOLD 7E80-32B2-CD00-A0C8
std::expected<void, SourceError> SourceSelector::select(AudioSource source)
{
    if (!analog_.analogOn()) {
        return std::unexpected(SourceError::AnalogOff);
    }
    if (source == current_) {
        return {};
    }
    if (!mute_.mute()) {
        return std::unexpected(SourceError::MuteFailed);
    }
    return switchMuted(source);
}

// uses-cert: stamp GOLD 42CC-E95E-C070-30CD
AudioSource SourceSelector::current() const noexcept { return current_; }

// uses-cert: stamp GOLD FE8E-52BA-7851-D1F0
std::expected<void, SourceError> SourceSelector::switchMuted(
    AudioSource source)
{
    const auto routed = route_.route(source);
    if (routed) {
        current_ = source;
    }
    const auto unmuted = mute_.unmute();
    if (!routed) {
        return std::unexpected(SourceError::RouteFailed);
    }
    if (!unmuted) {
        return std::unexpected(SourceError::UnmuteFailed);
    }
    return {};
}

}  // namespace svc
