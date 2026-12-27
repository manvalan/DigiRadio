// uses-cert: stamp-file GOLD BF77-3028-094C-959B
/// @file
/// The closing of an alarm.

#include "svc/alarm_wake_closing.hpp"

#include "svc/alarm_wake_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD CF5C-8A9B-7606-7081
void WakeClosing::start(const ClosingPlan& plan,
                        core::Instant<core::ms> now) noexcept
{
    left_ = plan;
    started_ = now;
}

// uses-cert: stamp GOLD 46C5-C1E5-5826-9596
void WakeClosing::advance(core::Instant<core::ms> now)
{
    if (left_.standby) {
        enterStandby();
    } else if (left_.volume) {
        restore(now);
    } else if (left_.supply) {
        release(now);
    }
}

// uses-cert: stamp GOLD FD00-35B4-79E8-A964
bool WakeClosing::done() const noexcept
{
    return !left_.standby && !left_.volume && !left_.supply;
}

// uses-cert: stamp GOLD F2BC-4949-BDFD-0D69
void WakeClosing::enterStandby()
{
    // Asked once; refused or not, the rest of the plan goes on.
    left_.standby = false;
    static_cast<void>(ports_.standby.enter());
}

// uses-cert: stamp GOLD F850-AE9F-BCA7-99A5
void WakeClosing::restore(core::Instant<core::ms> now)
{
    const bool set =
        ports_.volume.setVolume(ports_.chosen.volume()).has_value();
    left_.volume = !set && !expired(now);
}

// uses-cert: stamp GOLD 9984-D01E-9A2F-F5DB
void WakeClosing::release(core::Instant<core::ms> now)
{
    const bool released = ports_.supply.release().has_value();
    left_.supply = !released && !expired(now);
}

// uses-cert: stamp GOLD EF5B-24B0-3A99-B3AF
bool WakeClosing::expired(core::Instant<core::ms> now) const noexcept
{
    return now - started_ >= kAlarmWakeBudget;
}

}  // namespace svc
