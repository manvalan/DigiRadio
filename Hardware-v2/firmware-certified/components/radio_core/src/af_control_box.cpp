// uses-cert: stamp-file GOLD FA3E-6FCE-5B56-CA99
/// @file
/// The control box.

#include "radio/af_control_box.hpp"

namespace radio {

namespace {

/// What each event does to the counters.
// uses-cert: stamp GOLD 0A5C-894F-BD71-2374
struct Counting {
    AfStats& stats;

    // uses-cert: stamp GOLD 718D-0D7F-DB7C-06E8
    void operator()(const follow::FmHunted&) const { ++stats.counters.hunts; }
    // uses-cert: stamp GOLD 5986-AC73-E906-A6CF
    void operator()(const follow::FmSwitched& event) const
    {
        ++stats.counters.switches;
        stats.last = event.hop;
    }
    // uses-cert: stamp GOLD 0BFA-8EF2-E6FE-7221
    void operator()(const follow::DabHunted&) const
    {
        ++stats.counters.dabHunts;
    }
    // uses-cert: stamp GOLD 2684-AF20-3258-1A6A
    void operator()(const follow::DabSwitched&) const
    {
        ++stats.counters.dabSwitches;
        stats.fallback = FallbackState::OnOrigin;
    }
    // uses-cert: stamp GOLD 8E61-EA91-F968-9788
    void operator()(const follow::FellBack&) const
    {
        stats.fallback = FallbackState::OnFmFallback;
    }
    // uses-cert: stamp GOLD F2D0-BB14-C12A-614A
    void operator()(const follow::Returned&) const
    {
        ++stats.counters.dabReturns;
        stats.fallback = FallbackState::OnOrigin;
    }
    // uses-cert: stamp GOLD BC51-006F-AD5A-5C63
    void operator()(const follow::FallbackEnded&) const
    {
        stats.fallback = FallbackState::OnOrigin;
    }
};

}  // namespace

// uses-cert: stamp GOLD AA05-E7EF-A305-563D
AfControlBox::AfControlBox(IAfSettingsStore& store)
    : store_(store), settings_(store.load().value_or(AfSettingsNow{}))
{
}

// uses-cert: stamp GOLD 8CDE-E2A4-EE3D-D9DD
AfSettingsNow AfControlBox::settings() const
{
    const std::lock_guard lock(mutex_);
    return settings_;
}

// uses-cert: stamp GOLD 389F-CFA6-5765-77A0
AfStats AfControlBox::stats() const
{
    const std::lock_guard lock(mutex_);
    return stats_;
}

// uses-cert: stamp GOLD 854A-1085-1306-6A4C
std::expected<void, AfStoreError> AfControlBox::apply(const AfChange& change)
{
    const std::lock_guard lock(mutex_);
    const AfSettingsNow next{change.follow.value_or(settings_.follow),
                             change.back.value_or(settings_.back)};
    return store_.save(next).transform([&] { settings_ = next; });
}

// uses-cert: stamp GOLD 1DAA-FC50-5027-5BF5
void AfControlBox::note(const FollowEvent& event)
{
    const std::lock_guard lock(mutex_);
    std::visit(Counting{stats_}, event);
}

}  // namespace radio
