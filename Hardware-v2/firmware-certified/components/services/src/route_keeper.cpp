// uses-cert: stamp-file GOLD E0FA-4C44-C251-DB06
/// @file
/// Which source is really connected to the output.

#include "svc/route_keeper.hpp"

namespace svc {

namespace {

/// True for the two bands of the radio.
// uses-cert: stamp GOLD 28CE-DB87-F202-8154
bool isRadio(AudioSource source)
{
    return source == AudioSource::Fm || source == AudioSource::Dab;
}

}  // namespace

// uses-cert: stamp GOLD F50F-FAEC-70CD-4F6B
RouteKeeper::RouteKeeper(ISourceRoute& route, AudioSource initial)
    : route_(route),
      current_(initial),
      lastRadio_(isRadio(initial) ? initial : AudioSource::Fm)
{
}

// uses-cert: stamp GOLD BB6D-BD56-EC5F-C13E
void RouteKeeper::accept(AudioSource source) noexcept
{
    current_ = source;
    state_ = RouteState::Routed;
    if (isRadio(source)) {
        lastRadio_ = source;
    }
}

// uses-cert: stamp GOLD 712B-F528-05A9-DDCC
bool RouteKeeper::holds(AudioSource source) const noexcept
{
    return state_ == RouteState::Routed && source == current_;
}

// uses-cert: stamp GOLD 6874-DB6D-BD6C-CA3C
std::expected<void, SourceError> RouteKeeper::route(AudioSource target)
{
    if (route_.route(target)) {
        accept(target);
        return {};
    }
    const bool restored = route_.route(current_).has_value();
    state_ = restored ? RouteState::Routed : RouteState::Pending;
    return std::unexpected(SourceError::RouteFailed);
}

}  // namespace svc
