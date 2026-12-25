// uses-cert: stamp-file GOLD 8F65-2A3E-CA01-A42D
/// @file
/// Change of the audio source.

#include "svc/source_selector.hpp"

#include <algorithm>
#include <utility>

#include "svc/playback_constants.hpp"
#include "svc/source_constants.hpp"
#include "svc/switch_policy.hpp"

namespace svc {

namespace {

/// Bluetooth is a source only when the module receives sound.
// uses-cert: stamp GOLD 0C4D-AC0B-E424-A566
bool isSelectable(AudioSource source)
{
    return source != AudioSource::Bluetooth ||
           kBluetoothRole == BluetoothRole::Sink;
}

/// What a change reports: a refused route matters most, then a mute left
/// on, then the profile.
// uses-cert: stamp GOLD 6318-E00F-FF5E-635C
std::expected<void, SourceError> firstFailure(
    const std::expected<void, SourceError>& routed,
    const std::expected<void, SourceError>& opened)
{
    const bool refused =
        !routed && routed.error() == SourceError::RouteFailed;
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

}  // namespace

// uses-cert: stamp GOLD F4BF-AD40-597E-7C43
SourceSelector::SourceSelector(SourcePorts ports, AudioSource initial)
    : ports_(ports),
      gate_(ports.mute),
      keeper_(ports.route, ports.profile,
              isSelectable(initial) ? initial : AudioSource::Fm)
{
}

// uses-cert: stamp GOLD A64C-E7F7-03C1-C8CA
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

// uses-cert: stamp GOLD 1203-B4C8-917D-BF17
std::expected<void, SourceError> SourceSelector::sync()
{
    const std::lock_guard lock(mutex_);
    if (!ports_.analog.analogOn()) {
        return {};
    }
    refreshPower();
    // A pending profile waits for the next selection: sync does not mute an
    // audible radio again and again.
    const RouteState state = keeper_.state();
    if (state == RouteState::VolumeDue || state == RouteState::Pending) {
        return switchTo(keeper_.current());
    }
    return gate_.openIfLeftMuted();
}

// uses-cert: stamp GOLD 49B8-110C-3A1A-7F6E
SourceHold SourceSelector::hold()
{
    std::unique_lock lock(mutex_);
    return {std::move(lock), keeper_.current(), keeper_.lastRadio()};
}

// uses-cert: stamp GOLD 6313-1E65-0574-D338
AudioSource SourceSelector::current() const noexcept
{
    return keeper_.current();
}

// uses-cert: stamp GOLD A0D6-3766-5E00-0D5E
AudioSource SourceSelector::lastRadio() const noexcept
{
    return keeper_.lastRadio();
}

// uses-cert: stamp GOLD 1DF6-2842-CE3F-112C
void SourceSelector::refreshPower()
{
    const core::PowerEpoch epoch = ports_.analog.powerEpoch();
    if (epoch != powerEpoch_) {
        powerEpoch_ = epoch;
        keeper_.expire();
        gate_.forgetStandby();
    }
}

// uses-cert: stamp GOLD 9033-5F7F-024D-B5A5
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

// uses-cert: stamp GOLD EC01-5DC1-B537-9643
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

// uses-cert: stamp GOLD F640-01D3-A2DE-B5D2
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

// uses-cert: stamp GOLD 4CCE-46C7-B74A-4EAB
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

// uses-cert: stamp GOLD 9FD1-5BE2-B447-603C
std::expected<void, SourceError> SourceSelector::leave()
{
    const std::lock_guard lock(mutex_);
    refreshPower();
    if (!gate_.inStandby()) {
        return {};
    }
    if (!ports_.analog.analogOn()) {
        gate_.forgetStandby();
        keeper_.suspend();
        return {};
    }
    gate_.endStandby();
    if (keeper_.state() != RouteState::Routed) {
        return switchTo(keeper_.current());
    }
    return gate_.open();
}

}  // namespace svc
