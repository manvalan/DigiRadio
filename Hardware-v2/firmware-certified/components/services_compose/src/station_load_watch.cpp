// uses-cert: stamp-file GOLD F773-E7A5-7D18-EFC0
/// @file
/// Publication of a list that no longer changes under the services task.

#include "compose/station_load_watch.hpp"

namespace compose {

// uses-cert: stamp GOLD 8035-5878-9A53-3E93
StationLoadWatch::StationLoadWatch(svc::IStationLoad& loader) noexcept
    : loader_(loader)
{
}

// uses-cert: stamp GOLD 5ACA-6940-43F9-3F89
std::expected<void, svc::StationLoadError> StationLoadWatch::load()
{
    const auto loaded = loader_.load();
    if (loader_.condition() != svc::StationListCondition::NotLoaded) {
        // Release: a reader that sees the flag also sees the list.
        settled_.store(true, std::memory_order_release);
    }
    return loaded;
}

// uses-cert: stamp GOLD 30C1-3BC9-02F9-67F6
svc::StationListCondition StationLoadWatch::condition() const
{
    return loader_.condition();
}

// uses-cert: stamp GOLD 54B1-D6EE-A63F-1239
bool StationLoadWatch::settled() const noexcept
{
    return settled_.load(std::memory_order_acquire);
}

}  // namespace compose
