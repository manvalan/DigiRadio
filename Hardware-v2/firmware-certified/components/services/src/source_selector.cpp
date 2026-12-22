// uses-cert: stamp-file GOLD 726F-446C-3047-9ACB
/// @file
/// Change of the audio source.

#include "svc/source_selector.hpp"

#include <algorithm>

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

}  // namespace

// uses-cert: stamp GOLD F513-02C5-83EA-D227
SourceSelector::SourceSelector(SourcePorts ports, AudioSource initial)
    : ports_(ports),
      gate_(ports.mute),
      keeper_(ports.route,
              isSelectable(initial) ? initial : AudioSource::Fm)
{
}

// uses-cert: stamp GOLD 1F0A-2F98-5C36-B82F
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

// uses-cert: stamp GOLD E0A1-F2AA-24EC-7E71
std::expected<void, SourceError> SourceSelector::sync()
{
    const std::lock_guard lock(mutex_);
    if (!ports_.analog.analogOn()) {
        return {};
    }
    refreshPower();
    if (keeper_.state() != RouteState::Routed) {
        return switchTo(keeper_.current());
    }
    return gate_.openIfLeftMuted();
}

// uses-cert: stamp GOLD A03C-5DBC-A196-4642
AudioSource SourceSelector::current() const noexcept
{
    return keeper_.current();
}

// uses-cert: stamp GOLD 4781-C681-F372-D1E5
AudioSource SourceSelector::lastRadio() const noexcept
{
    return keeper_.lastRadio();
}

// uses-cert: stamp GOLD BA8E-8B56-149A-30CE
void SourceSelector::refreshPower()
{
    const core::PowerEpoch epoch = ports_.analog.powerEpoch();
    if (epoch != powerEpoch_) {
        powerEpoch_ = epoch;
        keeper_.expire();
        gate_.forgetStandby();
    }
}

// uses-cert: stamp GOLD 4367-EC56-B725-EFA4
std::expected<void, SourceError> SourceSelector::switchTo(AudioSource target)
{
    if (!gate_.close()) {
        return abortSwitch();
    }
    ports_.wait.wait(kSourceMuteSettle);
    if (const auto volume = applyDueVolume(); !volume) {
        return volume;
    }
    const auto routed = keeper_.route(target);
    const auto opened = gate_.open();
    if (!routed) {
        return routed;
    }
    return opened;
}

// uses-cert: stamp GOLD 2D9D-A327-F6B9-4452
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

// uses-cert: stamp GOLD 4EA1-20E7-32BC-1CE0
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

// uses-cert: stamp GOLD F031-B3B2-958C-9CB8
std::expected<void, SourceError> SourceSelector::applyDueVolume()
{
    if (keeper_.state() != RouteState::VolumeDue) {
        return {};
    }
    const auto due = std::min(ports_.chosen.volume(), kStartupVolumeMax);
    if (!ports_.volume.setVolume(due)) {
        return std::unexpected(SourceError::VolumeFailed);
    }
    keeper_.volumeApplied();
    return {};
}

// uses-cert: stamp GOLD 8A3B-E3F1-DE0A-B5E0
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

// uses-cert: stamp GOLD E0E0-7FD6-C8EF-67E3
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
