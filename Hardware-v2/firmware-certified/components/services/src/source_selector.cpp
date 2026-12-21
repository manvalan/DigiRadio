// uses-cert: stamp-file GOLD 53CA-8A73-820F-6503
/// @file
/// Change of the audio source.

#include "svc/source_selector.hpp"

#include "svc/source_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD A2B6-2393-830B-B337
SourceSelector::SourceSelector(SourcePorts ports, AudioSource initial)
    : ports_(ports), current_(initial)
{
}

// uses-cert: stamp GOLD 180A-5E2D-B8D3-F89B
std::expected<void, SourceError> SourceSelector::select(AudioSource source)
{
    if (!ports_.analog.analogOn()) {
        return std::unexpected(SourceError::AnalogOff);
    }
    if (source == current_) {
        return unmuteIfLeftMuted();
    }
    output_ = OutputSound::MaybeMuted;
    if (!ports_.mute.mute()) {
        // The mute failure is what is reported: a failed reopening leaves
        // the output MaybeMuted and is retried by the next selection.
        static_cast<void>(unmuteIfLeftMuted());
        return std::unexpected(SourceError::MuteFailed);
    }
    ports_.wait.wait(kSourceMuteSettleMs);
    return switchMuted(source);
}

// uses-cert: stamp GOLD 32DA-38F6-A46C-2CCD
AudioSource SourceSelector::current() const noexcept { return current_; }

// uses-cert: stamp GOLD D526-FDE0-7B7B-CECF
std::expected<void, SourceError> SourceSelector::switchMuted(
    AudioSource source)
{
    const auto routed = ports_.route.route(source);
    if (routed) {
        current_ = source;
    }
    const auto unmuted = ports_.mute.unmute();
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

// uses-cert: stamp GOLD 2ED0-8142-6803-B6AE
std::expected<void, SourceError> SourceSelector::unmuteIfLeftMuted()
{
    if (output_ == OutputSound::Audible) {
        return {};
    }
    if (!ports_.mute.unmute()) {
        return std::unexpected(SourceError::UnmuteFailed);
    }
    output_ = OutputSound::Audible;
    return {};
}

}  // namespace svc
