// uses-cert: stamp-file GOLD C16C-3729-DF18-C1D1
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

// uses-cert: stamp GOLD 96A2-3821-4E1D-8B37
SourceSelector::SourceSelector(SourcePorts ports, AudioSource initial)
    : ports_(ports),
      gate_(ports.mute),
      keeper_(ports.route,
              isSelectable(initial) ? initial : AudioSource::Fm)
{
}

// uses-cert: stamp GOLD 104E-05FF-71AD-6CC9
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

// uses-cert: stamp GOLD 8F4A-2A09-6050-FD21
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

// uses-cert: stamp GOLD 6946-8977-84E4-DE4E
AudioSource SourceSelector::current() const noexcept
{
    return keeper_.current();
}

// uses-cert: stamp GOLD 96E6-50D9-EA0B-994C
AudioSource SourceSelector::lastRadio() const noexcept
{
    return keeper_.lastRadio();
}

// uses-cert: stamp GOLD E785-F440-0954-EA40
void SourceSelector::refreshPower()
{
    const std::uint32_t cycles = ports_.analog.powerCycles();
    if (cycles != powerCycle_) {
        powerCycle_ = cycles;
        keeper_.expire();
    }
}

// uses-cert: stamp GOLD C3AA-60B4-8027-E07D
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

// uses-cert: stamp GOLD 4F50-4216-3DB2-3750
std::expected<void, SourceError> SourceSelector::reapply()
{
    if (!ports_.analog.analogOn()) {
        return std::unexpected(SourceError::AnalogOff);
    }
    refreshPower();
    keeper_.expire();
    return switchTo(keeper_.current());
}

// uses-cert: stamp GOLD 18BB-2F50-200A-864F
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

// uses-cert: stamp GOLD F484-E615-92E5-F85D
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

}  // namespace svc
