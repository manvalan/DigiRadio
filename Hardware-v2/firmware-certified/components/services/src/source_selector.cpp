// uses-cert: stamp-file GOLD DBA0-3A1B-8447-061F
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

// uses-cert: stamp GOLD 6649-AEFD-63B0-4F7A
SourceSelector::SourceSelector(SourcePorts ports, AudioSource initial)
    : ports_(ports),
      gate_(ports.mute),
      keeper_(ports.route,
              isSelectable(initial) ? initial : AudioSource::Fm)
{
}

// uses-cert: stamp GOLD 77CB-3410-84B5-63F3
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

// uses-cert: stamp GOLD 259B-55FB-EB98-331F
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

// uses-cert: stamp GOLD 0722-5CF3-6ABF-42BF
AudioSource SourceSelector::current() const noexcept
{
    return keeper_.current();
}

// uses-cert: stamp GOLD 8799-147C-721E-4D04
AudioSource SourceSelector::lastRadio() const noexcept
{
    return keeper_.lastRadio();
}

// uses-cert: stamp GOLD 629D-BDDC-C2BE-3A7C
void SourceSelector::refreshPower()
{
    const core::PowerEpoch cycles = ports_.analog.powerCycles();
    if (cycles != powerCycle_) {
        powerCycle_ = cycles;
        keeper_.expire();
        gate_.forgetStandby();
    }
}

// uses-cert: stamp GOLD 785B-EEB1-1A36-5AA1
std::expected<void, SourceError> SourceSelector::switchTo(AudioSource target)
{
    if (!gate_.close()) {
        return abortSwitch();
    }
    ports_.wait.wait(kSourceMuteSettleMs);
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

// uses-cert: stamp GOLD D4DC-4BEC-0E36-F64D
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

// uses-cert: stamp GOLD 32BD-A66F-6F6C-EE33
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

// uses-cert: stamp GOLD B610-DEFF-3BA5-3E0E
std::expected<void, SourceError> SourceSelector::applyDueVolume()
{
    if (keeper_.state() != RouteState::VolumeDue) {
        return {};
    }
    const int db = std::min(ports_.chosen.volumeDb(), kStartupVolumeMaxDb);
    if (!ports_.volume.setVolume(db)) {
        return std::unexpected(SourceError::VolumeFailed);
    }
    keeper_.volumeApplied();
    return {};
}

// uses-cert: stamp GOLD F354-D3B0-BC26-3351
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

// uses-cert: stamp GOLD 2036-FA91-7161-961D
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
