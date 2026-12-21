// uses-cert: stamp-file GOLD A0BA-B909-302A-A352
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

// uses-cert: stamp GOLD 656D-2A7B-748D-EEA6
SourceSelector::SourceSelector(SourcePorts ports, AudioSource initial)
    : ports_(ports),
      gate_(ports.mute),
      keeper_(ports.route,
              isSelectable(initial) ? initial : AudioSource::Fm)
{
}

// uses-cert: stamp GOLD D9C4-A499-17D8-35C6
std::expected<void, SourceError> SourceSelector::select(AudioSource source)
{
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

// uses-cert: stamp GOLD B405-DBA3-9E33-66CB
std::expected<void, SourceError> SourceSelector::sync()
{
    if (!ports_.analog.analogOn()) {
        return {};
    }
    refreshPower();
    if (keeper_.state() != RouteState::Routed) {
        return switchTo(keeper_.current());
    }
    return gate_.openIfLeftMuted();
}

// uses-cert: stamp GOLD FCFB-E469-83AF-D019
AudioSource SourceSelector::current() const noexcept
{
    return keeper_.current();
}

// uses-cert: stamp GOLD 428F-33BA-66E3-9ED5
AudioSource SourceSelector::lastRadio() const noexcept
{
    return keeper_.lastRadio();
}

// uses-cert: stamp GOLD 63A5-3B28-DDA7-B8C1
void SourceSelector::refreshPower()
{
    const std::uint32_t cycles = ports_.analog.powerCycles();
    if (cycles != powerCycle_) {
        powerCycle_ = cycles;
        keeper_.expire();
        gate_.forgetStandby();
    }
}

// uses-cert: stamp GOLD 5480-4EE9-15C7-53EC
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

// uses-cert: stamp GOLD 644E-555A-9CB8-E795
std::expected<void, SourceError> SourceSelector::reapply()
{
    if (!ports_.analog.analogOn()) {
        return std::unexpected(SourceError::AnalogOff);
    }
    refreshPower();
    keeper_.expire();
    return switchTo(keeper_.current());
}

// uses-cert: stamp GOLD 8498-2C84-2A91-E1FF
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

// uses-cert: stamp GOLD 0D04-EF2D-FFC7-693D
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

// uses-cert: stamp GOLD 797C-4A5E-9A23-8A3F
std::expected<void, SourceError> SourceSelector::enter()
{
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

// uses-cert: stamp GOLD AFF1-0D1F-32F3-DD54
std::expected<void, SourceError> SourceSelector::leave()
{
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
