// uses-cert: stamp-file GOLD AD0F-E741-AFFF-BFA1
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
// uses-cert: stamp GOLD EF54-8F80-08D8-A1D6
bool isSelectable(AudioSource source)
{
    return source != AudioSource::Bluetooth ||
           kBluetoothRole == BluetoothRole::Sink;
}

/// What a change reports: a refused route matters most, then a mute left
/// on, then the profile.
// uses-cert: stamp GOLD 68BB-846B-C20C-DD32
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
// uses-cert: stamp GOLD D0FC-33A1-59CE-9067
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

// uses-cert: stamp GOLD FC32-1218-98CD-0AFB
SourceSelector::SourceSelector(SourcePorts ports, AudioSource initial)
    : ports_(ports),
      gate_(ports.mute),
      keeper_(ports.route, ports.profile,
              isSelectable(initial) ? initial : AudioSource::Fm)
{
}

// uses-cert: stamp GOLD 1275-2B5D-A0EB-126F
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

// uses-cert: stamp GOLD B206-9EE9-F9ED-81C3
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

// uses-cert: stamp GOLD 9D78-9143-6DE1-A490
SourceHold SourceSelector::hold()
{
    std::unique_lock lock(mutex_);
    return {std::move(lock), keeper_.current(), keeper_.lastRadio()};
}

// uses-cert: stamp GOLD BB8A-EA01-9516-3DE3
AudioSource SourceSelector::current() const noexcept
{
    return keeper_.current();
}

// uses-cert: stamp GOLD 64FD-F1F0-A81C-7908
AudioSource SourceSelector::lastRadio() const noexcept
{
    return keeper_.lastRadio();
}

// uses-cert: stamp GOLD DCCF-C1AE-8433-B697
void SourceSelector::refreshPower()
{
    const core::PowerEpoch epoch = ports_.analog.powerEpoch();
    if (epoch != powerEpoch_) {
        powerEpoch_ = epoch;
        keeper_.expire();
        gate_.forgetStandby();
    }
}

// uses-cert: stamp GOLD ABB7-9216-B408-7231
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

// uses-cert: stamp GOLD 3BB0-8755-3A54-AD9D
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

// uses-cert: stamp GOLD 400E-ABA6-46DC-2C69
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

// uses-cert: stamp GOLD 381F-79E9-6266-2EE5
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

// uses-cert: stamp GOLD 855F-594A-98BD-9D65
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
