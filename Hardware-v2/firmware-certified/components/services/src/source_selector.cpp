// uses-cert: stamp-file GOLD 9866-2673-E0D2-CBCF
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

// uses-cert: stamp GOLD 7A7D-0508-E863-DAE9
SourceSelector::SourceSelector(SourcePorts ports, AudioSource initial)
    : ports_(ports),
      gate_(ports.mute),
      keeper_(ports.route,
              isSelectable(initial) ? initial : AudioSource::Fm)
{
}

// uses-cert: stamp GOLD E558-8DF7-E7C0-E1AA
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

// uses-cert: stamp GOLD D9BC-B77E-6D1E-30DC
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

// uses-cert: stamp GOLD A5DB-1F83-CB7A-DC40
AudioSource SourceSelector::current() const noexcept
{
    return keeper_.current();
}

// uses-cert: stamp GOLD 4898-251E-2181-EB19
AudioSource SourceSelector::lastRadio() const noexcept
{
    return keeper_.lastRadio();
}

// uses-cert: stamp GOLD B725-0F4A-BC8D-330F
void SourceSelector::refreshPower()
{
    const std::uint32_t cycles = ports_.analog.powerCycles();
    if (cycles != powerCycle_) {
        powerCycle_ = cycles;
        keeper_.expire();
        gate_.forgetStandby();
    }
}

// uses-cert: stamp GOLD F03F-9A9F-2EDA-872E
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

// uses-cert: stamp GOLD AFE0-82ED-EBD8-1B49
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

// uses-cert: stamp GOLD 00F7-535A-03E8-87A4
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

// uses-cert: stamp GOLD 1170-ECFF-CA85-3CF4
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

// uses-cert: stamp GOLD 21CE-7E74-DAC2-AF8A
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

// uses-cert: stamp GOLD BB61-E4E9-B1BB-ABA0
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
