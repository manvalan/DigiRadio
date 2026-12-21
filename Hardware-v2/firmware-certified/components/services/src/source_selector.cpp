// uses-cert: stamp-file GOLD 56A3-C28C-3A40-72BD
/// @file
/// Change of the audio source.

#include "svc/source_selector.hpp"

#include "svc/source_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 7E75-54EF-D2B0-262D
SourceSelector::SourceSelector(SourcePorts ports, AudioSource initial)
    : ports_(ports), gate_(ports.mute), current_(initial)
{
}

// uses-cert: stamp GOLD 1924-BA14-C1DD-3C05
std::expected<void, SourceError> SourceSelector::select(AudioSource source)
{
    if (!ports_.analog.analogOn()) {
        return std::unexpected(SourceError::AnalogOff);
    }
    if (source == current_) {
        return gate_.openIfLeftMuted();
    }
    if (!gate_.close()) {
        // The mute failure is what is reported: a failed reopening leaves
        // the output MaybeMuted and is retried by the next selection.
        static_cast<void>(gate_.open());
        return std::unexpected(SourceError::MuteFailed);
    }
    ports_.wait.wait(kSourceMuteSettleMs);
    return switchMuted(source);
}

// uses-cert: stamp GOLD 5EE2-1BCD-A309-EF5A
AudioSource SourceSelector::current() const noexcept { return current_; }

// uses-cert: stamp GOLD EFA6-F5E1-4260-05C0
std::expected<void, SourceError> SourceSelector::switchMuted(
    AudioSource source)
{
    const auto routed = ports_.route.route(source);
    if (routed) {
        current_ = source;
    }
    const auto opened = gate_.open();
    if (!routed) {
        return std::unexpected(SourceError::RouteFailed);
    }
    return opened;
}

}  // namespace svc
