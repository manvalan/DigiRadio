// uses-cert: stamp-file GOLD F78D-533A-9EDD-F1A7
/// @file
/// Change of the audio source.

#include "svc/source_selector.hpp"

#include <algorithm>
#include <utility>

#include "svc/playback_constants.hpp"
#include "svc/source_constants.hpp"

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

// uses-cert: stamp GOLD 51EE-2F3D-230C-D8B3
SourceSelector::SourceSelector(SourcePorts ports, AudioSource initial)
    : ports_(ports),
      gate_(ports.mute),
      keeper_(ports.route, ports.profile,
              isSelectable(initial) ? initial : AudioSource::Fm)
{
}

// uses-cert: stamp GOLD F539-5698-BE2F-E20A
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

// uses-cert: stamp GOLD 8800-9A0D-6EE4-9CF9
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

// uses-cert: stamp GOLD 49E3-08B6-D59B-32AD
SourceHold SourceSelector::hold()
{
    std::unique_lock lock(mutex_);
    return {std::move(lock), keeper_.current(), keeper_.lastRadio()};
}

// uses-cert: stamp GOLD 9DB2-CFC6-8714-7FE1
AudioSource SourceSelector::current() const noexcept
{
    return keeper_.current();
}

// uses-cert: stamp GOLD DDB4-A4F7-CABB-10FC
AudioSource SourceSelector::lastRadio() const noexcept
{
    return keeper_.lastRadio();
}

// uses-cert: stamp GOLD 43E8-99AE-DFD5-6DBE
void SourceSelector::refreshPower()
{
    const core::PowerEpoch epoch = ports_.analog.powerEpoch();
    if (epoch != powerEpoch_) {
        powerEpoch_ = epoch;
        keeper_.expire();
        gate_.forgetStandby();
    }
}

// uses-cert: stamp GOLD 05C4-221B-BFF4-4C81
std::expected<void, SourceError> SourceSelector::switchTo(AudioSource target)
{
    if (!gate_.close()) {
        return abortSwitch();
    }
    ports_.wait.wait(kSourceMuteSettle);
    if (const auto volume = applyDueVolume(keeper_, ports_);
        !volume) {
        return volume;
    }
    const auto routed = keeper_.route(target);
    return firstFailure(routed, gate_.open());
}

// uses-cert: stamp GOLD A436-DF57-5E9F-3915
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

// uses-cert: stamp GOLD 245E-B0C5-664A-749D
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

// uses-cert: stamp GOLD 164A-2CE2-4710-DAEF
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

// uses-cert: stamp GOLD E6B9-E2D0-380D-BF53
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
