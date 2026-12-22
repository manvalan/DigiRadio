// uses-cert: stamp-file GOLD F71F-AC2F-C761-23CA
/// @file
/// FM following.

#include "radio/fm_following.hpp"

namespace radio {

namespace {

/// A search from this station, when its PI and an alternative are known.
// uses-cert: stamp GOLD A71C-EDE6-9D1A-929F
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

// uses-cert: stamp GOLD 312D-E2AE-70D1-363A
FmFollowing::FmFollowing(IFmStationIdentity& station,
                         IFollowLog& log) noexcept
    : station_(station), log_(log)
{
}

// uses-cert: stamp GOLD 90DA-5837-123E-529E
RadioStatus FmFollowing::step(FollowDesk& desk, core::Instant<core::ms> now)
{
    return hunt_ ? search(desk, now) : watch(desk, now);
}

// uses-cert: stamp GOLD 85FC-6D5C-7B20-0A87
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

// uses-cert: stamp GOLD 55F4-4B6F-B7FB-82A2
void FmFollowing::track(const Listening& tuned, core::Instant<core::ms> now)
{
    if (tuned.fm != last_) {
        last_ = tuned.fm;
        station_.forget();
        policy_.stationChanged(now);
    }
}

// uses-cert: stamp GOLD EF37-5A8E-58F5-9B64
void FmFollowing::begin(const FmProbe& origin, core::Instant<core::ms> now)
{
    hunt_ = huntFrom(origin, station_.station());
    if (!hunt_) {
        policy_.hunted(now);
        return;
    }
    log_.note(follow::FmHunted{});
}

// uses-cert: stamp GOLD FCE7-D2B4-A273-6DB1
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

// uses-cert: stamp GOLD AC1E-4237-F458-942A
void FmFollowing::finish(core::Instant<core::ms> now)
{
    if (const auto hop = hunt_->hop()) {
        log_.note(follow::FmSwitched{*hop});
        last_ = hop->to;
    }
    policy_.hunted(now);
    hunt_.reset();
}

// uses-cert: stamp GOLD F853-8161-FDDA-BB65
void FmFollowing::interrupt(FollowDesk& desk)
{
    if (hunt_) {
        hunt_->abort(desk);
        hunt_.reset();
    }
}

// uses-cert: stamp GOLD 3ED3-4A03-902A-CCEB
void FmFollowing::cancel() noexcept
{
    hunt_.reset();
}

// uses-cert: stamp GOLD C7BC-10CE-B38E-9EF6
bool FmFollowing::isHunting() const noexcept
{
    return hunt_.has_value();
}

}  // namespace radio
