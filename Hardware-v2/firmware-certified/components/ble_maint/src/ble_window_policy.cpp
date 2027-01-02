// uses-cert: stamp-file GOLD A962-E22B-E4E6-4FFA
/// @file
/// The window of the maintenance BLE: its reasons to open and its hysteresis.

#include "ble_maint/ble_window_policy.hpp"

#include "ble_maint/ble_window_constants.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 0626-F890-6ADE-C558
BleWindowPolicy::BleWindowPolicy(core::Instant<core::ms> bootAt) noexcept
    : bootAt_(bootAt)
{
}

// uses-cert: stamp GOLD 6D87-21AC-5C02-7930
void BleWindowPolicy::observe(const LinkSample& sample)
{
    stability_.observe(sample.link, sample.at);
    noteSession(sample.session, sample.at);
    const WindowDecision next = decide(sample.at);
    if (next.state == WindowState::Open &&
        decision_.state == WindowState::Closed) {
        ++cycles_;
    }
    decision_ = next;
}

// uses-cert: stamp GOLD 4C72-000F-6949-A0B8
WindowDecision BleWindowPolicy::decision() const noexcept
{
    return decision_;
}

// uses-cert: stamp GOLD 416D-9859-E507-F294
std::uint32_t BleWindowPolicy::cycles() const noexcept { return cycles_; }

/// The end of a session starts its grace.
// uses-cert: stamp GOLD 1BF1-E2F2-6402-5412
void BleWindowPolicy::noteSession(SessionState session,
                                  core::Instant<core::ms> at)
{
    if (session_ == SessionState::Active && session == SessionState::None) {
        sessionEnd_ = at;
    }
    session_ = session;
}

/// An open window that has no reason left stays open, with the reason it
/// had, while the network settles.
// uses-cert: stamp GOLD 2EC9-E9F4-1BEB-13DD
WindowDecision BleWindowPolicy::decide(core::Instant<core::ms> now) const
{
    const auto reason = reasonToOpen(now);
    if (reason) {
        return WindowDecision{WindowState::Open, *reason};
    }
    const bool settling =
        stability_.healthAt(now) == NetworkHealth::Settling;
    if (decision_.state == WindowState::Open && settling) {
        return decision_;
    }
    return WindowDecision{WindowState::Closed, BleWindowReason::Stable};
}

// uses-cert: stamp GOLD 4F96-6687-B19E-4A8E
std::optional<BleWindowReason> BleWindowPolicy::reasonToOpen(
    core::Instant<core::ms> now) const
{
    if (session_ == SessionState::Active) {
        return BleWindowReason::Session;
    }
    const auto network = networkReason(now);
    if (network) {
        return network;
    }
    if (now - bootAt_ < kBleBootWindow) {
        return BleWindowReason::AfterBoot;
    }
    if (inGrace(now)) {
        return BleWindowReason::Session;
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 040B-6E9D-258D-F224
std::optional<BleWindowReason> BleWindowPolicy::networkReason(
    core::Instant<core::ms> now) const
{
    switch (stability_.healthAt(now)) {
    case NetworkHealth::Down:
        return BleWindowReason::NoAddress;
    case NetworkHealth::Unstable:
        return BleWindowReason::Unstable;
    case NetworkHealth::Settling:
    case NetworkHealth::Stable:
        break;
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD AB74-6EDF-56EA-DEC9
bool BleWindowPolicy::inGrace(core::Instant<core::ms> now) const
{
    return sessionEnd_ && now - *sessionEnd_ < kBleAfterSessionGrace;
}

}  // namespace ble_maint
