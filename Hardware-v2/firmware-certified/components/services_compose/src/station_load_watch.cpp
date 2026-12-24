// uses-cert: stamp-file GOLD 2C77-E073-065F-D00D
/// @file
/// Publication of a list that no longer changes under the services task.

#include "compose/station_load_watch.hpp"

namespace compose {

// uses-cert: stamp GOLD E7CC-D033-436E-1AB9
StationLoadWatch::StationLoadWatch(svc::IStationLoad& loader) noexcept
    : loader_(loader)
{
}

// uses-cert: stamp GOLD 79BA-BA9E-DA1D-67B6
std::expected<void, svc::StationLoadError> StationLoadWatch::load()
{
    const auto loaded = loader_.load();
    if (loader_.condition() != svc::StationListCondition::NotLoaded) {
        // Release: a reader that sees the flag also sees the list.
        settled_.store(true, std::memory_order_release);
    }
    return loaded;
}

// uses-cert: stamp GOLD EEC1-B3AB-1198-F31C
svc::StationListCondition StationLoadWatch::condition() const
{
    return loader_.condition();
}

// uses-cert: stamp GOLD 386C-C925-5CE5-7825
bool StationLoadWatch::settled() const noexcept
{
    return settled_.load(std::memory_order_acquire);
}

}  // namespace compose
