// uses-cert: stamp-file GOLD FEA1-EED8-A6CC-DBE3
/// @file
/// The control box.

#include "radio/af_control_box.hpp"

namespace radio {

namespace {

/// What each event does to the counters.
// uses-cert: stamp GOLD 4D43-514D-0369-48C8
struct Counting {
    AfStats& stats;

    // uses-cert: stamp GOLD 257B-98DF-3A0A-9979
    void operator()(const follow::FmHunted&) const { ++stats.counters.hunts; }
    // uses-cert: stamp GOLD AE47-F703-21A8-CA4B
    void operator()(const follow::FmSwitched& event) const
    {
        ++stats.counters.switches;
        stats.last = event.hop;
    }
    // uses-cert: stamp GOLD F30A-59E7-7074-F728
    void operator()(const follow::DabHunted&) const
    {
        ++stats.counters.dabHunts;
    }
    // uses-cert: stamp GOLD 7086-38C0-B4B1-9A73
    void operator()(const follow::DabSwitched&) const
    {
        ++stats.counters.dabSwitches;
        stats.fallback = FallbackState::OnOrigin;
    }
    // uses-cert: stamp GOLD B16C-7133-DA65-C5B6
    void operator()(const follow::FellBack&) const
    {
        stats.fallback = FallbackState::OnFmFallback;
    }
    // uses-cert: stamp GOLD 231B-127F-F43C-56CC
    void operator()(const follow::Returned&) const
    {
        ++stats.counters.dabReturns;
        stats.fallback = FallbackState::OnOrigin;
    }
    // uses-cert: stamp GOLD 48F5-48BD-C2B7-D613
    void operator()(const follow::FallbackEnded&) const
    {
        stats.fallback = FallbackState::OnOrigin;
    }
};

}  // namespace

// uses-cert: stamp GOLD 561D-E2EC-125C-1082
AfControlBox::AfControlBox(IAfSettingsStore& store)
    : store_(store), settings_(store.load().value_or(AfSettingsNow{}))
{
}

// uses-cert: stamp GOLD 8B75-B29C-50E8-EB44
AfSettingsNow AfControlBox::settings() const
{
    const std::lock_guard lock(mutex_);
    return settings_;
}

// uses-cert: stamp GOLD B1A1-46F5-501A-10F0
AfStats AfControlBox::stats() const
{
    const std::lock_guard lock(mutex_);
    return stats_;
}

// uses-cert: stamp GOLD 7697-2012-F129-8F8C
std::expected<void, AfStoreError> AfControlBox::apply(const AfChange& change)
{
    const std::lock_guard lock(mutex_);
    const AfSettingsNow next{change.follow.value_or(settings_.follow),
                             change.back.value_or(settings_.back)};
    return store_.save(next).transform([&] { settings_ = next; });
}

// uses-cert: stamp GOLD 90A3-5E6B-AC63-88B7
void AfControlBox::note(const FollowEvent& event)
{
    const std::lock_guard lock(mutex_);
    std::visit(Counting{stats_}, event);
}

}  // namespace radio
