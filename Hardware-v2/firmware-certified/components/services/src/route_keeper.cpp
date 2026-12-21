// uses-cert: stamp-file GOLD 07CE-39D2-DD5C-B01B
/// @file
/// Which source is really connected to the output.

#include "svc/route_keeper.hpp"

namespace svc {

// uses-cert: stamp GOLD 8ED5-66A0-D0CD-302B
bool RouteKeeper::holds(AudioSource source) const noexcept
{
    return state_ == RouteState::Routed && source == current_;
}

// uses-cert: stamp GOLD 1B14-FA9F-537F-53C4
std::expected<void, SourceError> RouteKeeper::route(AudioSource target)
{
    if (route_.route(target)) {
        current_ = target;
        state_ = RouteState::Routed;
        return {};
    }
    const bool restored = route_.route(current_).has_value();
    state_ = restored ? RouteState::Routed : RouteState::Pending;
    return std::unexpected(SourceError::RouteFailed);
}

}  // namespace svc
