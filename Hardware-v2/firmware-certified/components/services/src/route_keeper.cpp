// uses-cert: stamp-file GOLD 7D51-FCAF-6A69-C95C
/// @file
/// Which source is really connected to the output.

#include "svc/route_keeper.hpp"

namespace svc {

namespace {

/// True for the two bands of the radio.
// uses-cert: stamp GOLD C4FF-831D-4FEB-4620
bool isRadio(AudioSource source)
{
    return source == AudioSource::Fm || source == AudioSource::Dab;
}

}  // namespace

// uses-cert: stamp GOLD 328F-FF4F-5B6E-F875
RouteKeeper::RouteKeeper(ISourceRoute& route, ISourceProfile& profile,
                         AudioSource initial)
    : route_(route),
      profile_(profile),
      current_(initial),
      lastRadio_(isRadio(initial) ? initial : AudioSource::Fm)
{
}

// uses-cert: stamp GOLD C907-DB7E-3D52-683F
bool RouteKeeper::holds(AudioSource source) const noexcept
{
    return state_ == RouteState::Routed && source == current_;
}

// uses-cert: stamp GOLD EFEC-8C30-8857-4D59
void RouteKeeper::suspend() noexcept
{
    if (state_ == RouteState::Routed ||
        state_ == RouteState::ProfilePending) {
        state_ = RouteState::Pending;
    }
}

// uses-cert: stamp GOLD AAB6-D98B-085A-C70F
std::expected<void, SourceError> RouteKeeper::route(AudioSource target)
{
    if (const auto routed = route_.route(target); !routed) {
        // A held route never left the old source: nothing to write back.
        if (isHeld(routed.error())) {
            return routed;
        }
        restore();
        return std::unexpected(SourceError::RouteFailed);
    }
    current_ = target;
    if (isRadio(target)) {
        lastRadio_ = target;
    }
    return shape();
}

// uses-cert: stamp GOLD 7A5A-ECD0-B809-CBE6
std::expected<void, SourceError> RouteKeeper::shape()
{
    if (!profile_.apply(current_)) {
        state_ = RouteState::ProfilePending;
        return std::unexpected(SourceError::ProfileFailed);
    }
    state_ = RouteState::Routed;
    return {};
}

// uses-cert: stamp GOLD 1F4D-C7EA-525D-C89D
void RouteKeeper::restore()
{
    const bool shaped = state_ == RouteState::Routed;
    if (!route_.route(current_)) {
        state_ = RouteState::Pending;
        return;
    }
    state_ = RouteState::Routed;
    if (!shaped) {
        // The route error is the one reported; a pending profile is kept in
        // the state.
        static_cast<void>(shape());
    }
}

}  // namespace svc
