// uses-cert: stamp-file GOLD 3DD8-4217-870A-8622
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

// uses-cert: stamp GOLD 6992-4050-38C9-7ADE
RouteKeeper::RouteKeeper(ISourceRoute& route, AudioSource initial)
    : route_(route),
      current_(initial),
      lastRadio_(isRadio(initial) ? initial : AudioSource::Fm)
{
}

// uses-cert: stamp GOLD 7EB3-56CD-29FE-82FC
void RouteKeeper::accept(AudioSource source) noexcept
{
    current_ = source;
    state_ = RouteState::Routed;
    if (isRadio(source)) {
        lastRadio_ = source;
    }
}

// uses-cert: stamp GOLD B853-3C9E-A6F1-D962
bool RouteKeeper::holds(AudioSource source) const noexcept
{
    return state_ == RouteState::Routed && source == current_;
}

// uses-cert: stamp GOLD 7F76-3431-11A4-416E
void RouteKeeper::suspend() noexcept
{
    if (state_ == RouteState::Routed) {
        state_ = RouteState::Pending;
    }
}

// uses-cert: stamp GOLD EB0F-6DE0-09A3-8D50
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
