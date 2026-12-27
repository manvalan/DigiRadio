// uses-cert: stamp-file GOLD 9D10-5A72-17DD-E123
/// @file
/// Change of the audio source.

#include "svc/source_selector.hpp"

#include <algorithm>
#include <utility>

#include "svc/playback_constants.hpp"
#include "svc/source_constants.hpp"
#include "svc/source_selectability.hpp"
#include "svc/switch_policy.hpp"

namespace svc {

namespace {

/// Whether the product lets that source be listened to.
// uses-cert: stamp GOLD 8139-E99C-ABCE-EAEF
bool isSelectable(AudioSource source)
{
    return kRoleSelectability.of(source) == Selectability::Selectable;
}

/// What a change reports: a refused route matters most, then a mute left
/// on, then the profile.
// uses-cert: stamp GOLD 035A-6189-EE47-4248
std::expected<void, SourceError> firstFailure(
    const std::expected<void, SourceError>& routed,
    const std::expected<void, SourceError>& opened)
{
    const bool refused = !routed
        && (routed.error() == SourceError::RouteFailed
            || isHeld(routed.error()));
    if (!refused && !opened) {
        return opened;
    }
    return routed;
}

/// Sets the start-up volume of a DSP just powered.
// uses-cert: stamp GOLD 391D-7C67-D626-3CF3
std::expected<void, SourceError> applyDueVolume(RouteKeeper& keeper,
                                                const SourcePorts& ports)
{
    if (keeper.state() != RouteState::VolumeDue) {
        return {};
    }
    const auto due = std::min(ports.chosen.volume(), kStartupVolumeMax);
    if (!ports.volume.setVolume(due)) {
        return std::unexpected(SourceError::VolumeFailed);
    }
    keeper.volumeApplied();
    return {};
}

/// Whether the DSP still waits for its start-up volume or its route: then
/// it is never only unmuted, it goes through the whole switch.
// uses-cert: stamp GOLD 3021-224A-3672-0736
bool owesTheSwitch(const RouteKeeper& keeper) noexcept
{
    const RouteState state = keeper.state();
    return state == RouteState::VolumeDue || state == RouteState::Pending;
}

}  // namespace

// uses-cert: stamp GOLD C254-49D1-422A-8DE7
SourceSelector::SourceSelector(SourcePorts ports, AudioSource initial)
    : ports_(ports),
      gate_(ports.mute),
      keeper_(ports.route, ports.profile,
              isSelectable(initial) ? initial : AudioSource::Fm)
{
}

// uses-cert: stamp GOLD 4F8E-570E-41AD-D779
std::expected<void, SourceError> SourceSelector::select(AudioSource source)
{
    const std::lock_guard lock(mutex_);
    if (!isSelectable(source)) {
        return std::unexpected(SourceError::Unavailable);
    }
    if (!ports_.analog.analogOn()) {
        return std::unexpected(SourceError::AnalogOff);
    }
    refreshPower();
    if (keeper_.holds(source)) {
        return gate_.openIfLeftMuted();
    }
    return switchTo(source);
}

// uses-cert: stamp GOLD 93CB-46A5-FF2E-B97E
std::expected<void, SourceError> SourceSelector::sync()
{
    const std::lock_guard lock(mutex_);
    if (!ports_.analog.analogOn()) {
        return {};
    }
    refreshPower();
    // A pending profile waits for the next selection: sync does not mute an
    // audible radio again and again.
    if (owesTheSwitch(keeper_)) {
        return switchTo(keeper_.current());
    }
    return gate_.openIfLeftMuted();
}

// uses-cert: stamp GOLD AB91-B683-36F2-4DBE
SourceHold SourceSelector::hold()
{
    std::unique_lock lock(mutex_);
    return {std::move(lock), keeper_.current(), keeper_.lastRadio()};
}

// uses-cert: stamp GOLD 2868-DC64-7D3C-7FA5
AudioSource SourceSelector::current() const noexcept
{
    return keeper_.current();
}

// uses-cert: stamp GOLD 118E-2349-C16A-F03A
AudioSource SourceSelector::lastRadio() const noexcept
{
    return keeper_.lastRadio();
}

// uses-cert: stamp GOLD D868-9A88-8A27-F840
void SourceSelector::refreshPower()
{
    const core::PowerEpoch epoch = ports_.analog.powerEpoch();
    if (epoch != powerEpoch_) {
        powerEpoch_ = epoch;
        keeper_.expire();
        gate_.forgetStandby();
    }
}

// uses-cert: stamp GOLD 7F06-7E4B-26B9-A8A7
std::expected<void, SourceError> SourceSelector::switchTo(AudioSource target)
{
    if (!ports_.switching.before(gate_)) {
        return abortSwitch();
    }
    if (const auto volume = applyDueVolume(keeper_, ports_);
        !volume) {
        return volume;
    }
    const auto routed = keeper_.route(target);
    return firstFailure(routed, ports_.switching.after(gate_));
}

// uses-cert: stamp GOLD 2E73-9165-1B18-495C
std::expected<void, SourceError> SourceSelector::reapply()
{
    const std::lock_guard lock(mutex_);
    if (!ports_.analog.analogOn()) {
        return std::unexpected(SourceError::AnalogOff);
    }
    refreshPower();
    keeper_.expire();
    return switchTo(keeper_.current());
}

// uses-cert: stamp GOLD 7440-EDF0-7AC1-7048
std::expected<void, SourceError> SourceSelector::abortSwitch()
{
    // A DSP still without its start-up volume is not reopened. Otherwise the
    // mute failure is what is reported: a failed reopening leaves the output
    // MaybeMuted and is retried later.
    if (keeper_.state() != RouteState::VolumeDue) {
        static_cast<void>(gate_.open());
    }
    return std::unexpected(SourceError::MuteFailed);
}

// uses-cert: stamp GOLD 6B7F-A840-8391-B771
std::expected<void, SourceError> SourceSelector::enter()
{
    const std::lock_guard lock(mutex_);
    if (!ports_.analog.analogOn()) {
        return std::unexpected(SourceError::AnalogOff);
    }
    refreshPower();
    if (gate_.inStandby()) {
        return {};
    }
    if (!gate_.close()) {
        return abortSwitch();
    }
    gate_.holdStandby();
    return {};
}

// uses-cert: stamp GOLD 8FAC-38DC-9563-1CB2
std::expected<void, SourceError> SourceSelector::leave()
{
    const std::lock_guard lock(mutex_);
    refreshPower();
    if (!gate_.inStandby()) {
        // A reopening that failed is still owed: it is asked again, not
        // told as done, and as the sync asks it.
        return owesTheSwitch(keeper_) ? switchTo(keeper_.current())
                                      : gate_.openIfLeftMuted();
    }
    if (!ports_.analog.analogOn()) {
        gate_.forgetStandby();
        keeper_.suspend();
        return {};
    }
    if (keeper_.state() != RouteState::Routed) {
        gate_.endStandby();
        return switchTo(keeper_.current());
    }
    // A held sound keeps the standby; any other failed unmute is asked
    // again by the next leave or by the sync.
    return gate_.leaveStandby();
}

}  // namespace svc
