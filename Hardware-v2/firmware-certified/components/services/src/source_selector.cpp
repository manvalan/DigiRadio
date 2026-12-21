// uses-cert: stamp-file GOLD 78E2-FC25-BC8E-F1BF
/// @file
/// Change of the audio source.

#include "svc/source_selector.hpp"

namespace svc {

// uses-cert: stamp GOLD E654-A28D-2630-8781
SourceSelector::SourceSelector(ISourceRoute& route, IMute& mute,
                               const IAnalogStatus& analog,
                               AudioSource initial)
    : route_(route), mute_(mute), analog_(analog), current_(initial)
{
}

// uses-cert: stamp GOLD 78F6-4D16-B95B-286C
std::expected<void, SourceError> SourceSelector::select(AudioSource source)
{
    if (!analog_.analogOn()) {
        return std::unexpected(SourceError::AnalogOff);
    }
    if (source == current_) {
        return unmuteIfLeftMuted();
    }
    output_ = OutputSound::MaybeMuted;
    if (!mute_.mute()) {
        return std::unexpected(SourceError::MuteFailed);
    }
    return switchMuted(source);
}

// uses-cert: stamp GOLD 89C1-D1A2-3F32-A5FB
AudioSource SourceSelector::current() const noexcept { return current_; }

// uses-cert: stamp GOLD D368-F00F-9534-72A5
std::expected<void, SourceError> SourceSelector::switchMuted(
    AudioSource source)
{
    const auto routed = route_.route(source);
    if (routed) {
        current_ = source;
    }
    const auto unmuted = mute_.unmute();
    if (unmuted) {
        output_ = OutputSound::Audible;
    }
    if (!routed) {
        return std::unexpected(SourceError::RouteFailed);
    }
    if (!unmuted) {
        return std::unexpected(SourceError::UnmuteFailed);
    }
    return {};
}

// uses-cert: stamp GOLD BF40-2BE7-7B39-8FD0
std::expected<void, SourceError> SourceSelector::unmuteIfLeftMuted()
{
    if (output_ == OutputSound::Audible) {
        return {};
    }
    if (!mute_.unmute()) {
        return std::unexpected(SourceError::UnmuteFailed);
    }
    output_ = OutputSound::Audible;
    return {};
}

}  // namespace svc
