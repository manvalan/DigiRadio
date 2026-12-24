// uses-cert: stamp-file GOLD DB11-60AB-A60C-F0AC
/// @file
/// FM following.

#include "radio/fm_following.hpp"

namespace radio {

namespace {

/// A search from this station, when its PI and an alternative are known.
// uses-cert: stamp GOLD 6B97-B05F-1A8A-FC59
std::optional<FmHunt> huntFrom(FmProbe home,
                               const std::optional<FmStation>& station)
{
    if (!station) {
        return std::nullopt;
    }
    const auto places = candidatesOf(station->alternates, home.frequency);
    if (places.size() == 0) {
        return std::nullopt;
    }
    home.pi = station->pi;
    return FmHunt(home, places);
}

}  // namespace

// uses-cert: stamp GOLD 0D2C-6F86-C95D-18A0
FmFollowing::FmFollowing(IFmStationIdentity& station,
                         IFollowLog& log) noexcept
    : station_(station), log_(log)
{
}

// uses-cert: stamp GOLD 214F-040C-2CDF-B5C1
RadioStatus FmFollowing::step(FollowDesk& desk, core::Instant<core::ms> now)
{
    return hunt_ ? search(desk, now) : watch(desk, now);
}

// uses-cert: stamp GOLD 65A9-EFE0-A037-477B
RadioStatus FmFollowing::watch(FollowDesk& desk, core::Instant<core::ms> now)
{
    const auto tuned = desk.listening();
    track(tuned, now);
    if (!tuned.fm) {
        return {};
    }
    const auto signal = desk.measure();
    if (!signal) {
        return std::unexpected(signal.error());
    }
    // A station without RDS only has no alternatives.
    static_cast<void>(station_.read(desk.hardware()));
    policy_.observe(signal->rssi);
    if (policy_.need(now) == HuntNeed::Hunt) {
        begin({*tuned.fm, signal->rssi, signal->validity}, now);
    }
    return {};
}

// uses-cert: stamp GOLD 4907-5E41-8EAB-A972
void FmFollowing::track(const Listening& tuned, core::Instant<core::ms> now)
{
    if (tuned.fm != last_) {
        last_ = tuned.fm;
        station_.forget();
        policy_.stationChanged(now);
    }
}

// uses-cert: stamp GOLD 2EA8-F4C3-8858-CB22
void FmFollowing::begin(const FmProbe& origin, core::Instant<core::ms> now)
{
    hunt_ = huntFrom(origin, station_.station());
    if (!hunt_) {
        policy_.hunted(now);
        return;
    }
    log_.note(follow::FmHunted{});
}

// uses-cert: stamp GOLD D686-0732-327A-2C32
RadioStatus FmFollowing::search(FollowDesk& desk, core::Instant<core::ms> now)
{
    const auto state = hunt_->advance(desk, station_);
    if (!state) {
        interrupt(desk);
        policy_.hunted(now);
        return std::unexpected(state.error());
    }
    if (*state != HuntState::Searching) {
        finish(now);
    }
    return {};
}

// uses-cert: stamp GOLD DF3E-49DF-C70C-D97A
void FmFollowing::finish(core::Instant<core::ms> now)
{
    if (const auto hop = hunt_->hop()) {
        log_.note(follow::FmSwitched{*hop});
        last_ = hop->to;
    }
    policy_.hunted(now);
    hunt_.reset();
}

// uses-cert: stamp GOLD F2C0-18E3-F4AA-8921
void FmFollowing::interrupt(FollowDesk& desk)
{
    endHunt(hunt_, desk);
}

// uses-cert: stamp GOLD 70D2-5312-5B62-7FBC
void FmFollowing::cancel() noexcept
{
    hunt_.reset();
}

// uses-cert: stamp GOLD A0A5-DC33-44F4-6F5F
bool FmFollowing::isHunting() const noexcept
{
    return hunt_.has_value();
}

}  // namespace radio
