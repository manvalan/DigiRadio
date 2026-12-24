// uses-cert: stamp-file GOLD B3B6-F376-B0F1-BEBA
/// @file
/// The follow controller.

#include "radio/follow_controller.hpp"

#include <utility>
#include <variant>

#include "radio/follow_constants.hpp"

namespace radio {

namespace {

/// Whether the command tunes the radio elsewhere by itself.
// uses-cert: stamp GOLD B602-BDCB-824D-D0C0
bool isRetune(const RadioCommand& command) noexcept
{
    return std::holds_alternative<command::TuneFm>(command) ||
           std::holds_alternative<command::TuneDab>(command) ||
           std::holds_alternative<command::Shutdown>(command);
}

/// Whether the user chooses what to hear.
// uses-cert: stamp GOLD D806-AA76-B97A-4F04
bool isChoice(const RadioCommand& command) noexcept
{
    return isRetune(command) ||
           std::holds_alternative<command::StartService>(command) ||
           std::holds_alternative<command::StopService>(command);
}

}  // namespace

// uses-cert: stamp GOLD 6D3E-5CB2-E58B-5D96
FollowController::FollowController(const FollowParts& parts) noexcept
    : parts_(parts)
{
}

// uses-cert: stamp GOLD EE5E-E488-CC88-75E4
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

// uses-cert: stamp GOLD DCE5-FCAC-BC16-B396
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

// uses-cert: stamp GOLD FCAC-271A-18E6-02B5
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

// uses-cert: stamp GOLD 556F-CDD9-126C-6582
bool FollowController::isAllowed() const
{
    return parts_.control.settings().follow == AfFollow::Enabled &&
           parts_.use.use() == RadioUse::Listening;
}

// uses-cert: stamp GOLD 5ADD-923B-DAAD-CE3C
void FollowController::follow(const Listening& now)
{
    if (!now.band) {
        asked_ = HandBack::None;
        parts_.fm.cancel();
        parts_.dab.cancel();
    }
}

// uses-cert: stamp GOLD AC24-4094-6396-C9DD
core::Delay<core::ms> FollowController::period(
    core::Delay<core::ms> usual) const
{
    return isBusy() ? kFollowStepPeriod : usual;
}

// uses-cert: stamp GOLD 3B8D-9E8C-CCFB-40CC
void FollowController::prepareFor(const RadioCommand& command)
{
    if (isChoice(command)) {
        parts_.dab.release();
    }
    if (isBusy()) {
        asked_ = isRetune(command) ? HandBack::Drop : HandBack::Restore;
    }
}

// uses-cert: stamp GOLD 4E1C-92A8-8D07-06FE
bool FollowController::isBusy() const
{
    return parts_.fm.isHunting() || parts_.dab.isHunting();
}

}  // namespace radio
