// uses-cert: stamp-file GOLD F6D7-EEE9-3D54-58B8
/// @file
/// The follow controller.

#include "radio/follow_controller.hpp"

#include <utility>
#include <variant>

#include "radio/follow_constants.hpp"

namespace radio {

namespace {

/// Whether the command tunes the radio elsewhere by itself.
// uses-cert: stamp GOLD 0322-628A-77F4-FC8F
bool isRetune(const RadioCommand& command) noexcept
{
    return std::holds_alternative<command::TuneFm>(command) ||
           std::holds_alternative<command::TuneDab>(command) ||
           std::holds_alternative<command::Shutdown>(command);
}

/// Whether the user chooses what to hear.
// uses-cert: stamp GOLD 9CB0-6B34-2DF2-E5FD
bool isChoice(const RadioCommand& command) noexcept
{
    return isRetune(command) ||
           std::holds_alternative<command::StartService>(command) ||
           std::holds_alternative<command::StopService>(command);
}

}  // namespace

// uses-cert: stamp GOLD AB60-4DD4-2934-1394
FollowController::FollowController(const FollowParts& parts) noexcept
    : parts_(parts)
{
}

// uses-cert: stamp GOLD 8CCD-ED86-DE52-7A93
RadioStatus FollowController::run(RadioHardware& radio)
{
    const HandBack asked = std::exchange(asked_, HandBack::None);
    RadioDesk tuning(radio, parts_.delay);
    FollowDesk desk(tuning, radio, parts_.delay);
    if (asked != HandBack::None) {
        return handBack(desk, asked);
    }
    if (!isAllowed()) {
        parts_.dab.release();
        return isBusy() ? handBack(desk, HandBack::Restore) : RadioStatus{};
    }
    return advance(desk);
}

// uses-cert: stamp GOLD 6202-3C4E-8F48-D641
RadioStatus FollowController::advance(FollowDesk& desk)
{
    const core::Instant<core::ms> now = parts_.clock.now();
    if (parts_.fm.isHunting()) {
        return parts_.fm.step(desk, now);
    }
    const RadioStatus dab = parts_.dab.step(
        {desk, now, parts_.control.settings().back});
    if (!dab || parts_.dab.isHunting() ||
        desk.listening().band != Band::Fm) {
        return dab;
    }
    return parts_.fm.step(desk, now);
}

// uses-cert: stamp GOLD AE3D-1C4D-5663-DF75
RadioStatus FollowController::handBack(FollowDesk& desk, HandBack how)
{
    if (how == HandBack::Restore) {
        parts_.fm.interrupt(desk);
        parts_.dab.interrupt(desk);
        return {};
    }
    parts_.fm.cancel();
    parts_.dab.cancel();
    return desk.mute(AudioMute::Unmuted);
}

// uses-cert: stamp GOLD DFC7-FCC6-D4DF-3B42
bool FollowController::isAllowed() const
{
    return parts_.control.settings().follow == AfFollow::Enabled &&
           parts_.use.use() == RadioUse::Listening;
}

// uses-cert: stamp GOLD 926F-D207-D8A9-5701
void FollowController::follow(const Listening& now)
{
    if (!now.band) {
        asked_ = HandBack::None;
        parts_.fm.cancel();
        parts_.dab.cancel();
    }
}

// uses-cert: stamp GOLD 04B3-13B2-448A-12A6
core::Delay<core::ms> FollowController::period(
    core::Delay<core::ms> usual) const
{
    return isBusy() ? kFollowStepPeriod : usual;
}

// uses-cert: stamp GOLD 72EA-CAE7-32A7-9111
void FollowController::prepareFor(const RadioCommand& command)
{
    if (isChoice(command)) {
        parts_.dab.release();
    }
    if (isBusy()) {
        asked_ = isRetune(command) ? HandBack::Drop : HandBack::Restore;
    }
}

// uses-cert: stamp GOLD 9F41-8E27-C68D-B224
bool FollowController::isBusy() const
{
    return parts_.fm.isHunting() || parts_.dab.isHunting();
}

}  // namespace radio
