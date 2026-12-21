// uses-cert: stamp-file GOLD 48EB-B768-27AC-061F
/// @file
/// Change of the audio source.

#include "svc/source_selector.hpp"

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

// uses-cert: stamp GOLD 3B03-5766-1071-E7DE
SourceSelector::SourceSelector(SourcePorts ports, AudioSource initial)
    : ports_(ports),
      gate_(ports.mute),
      keeper_(ports.route,
              isSelectable(initial) ? initial : AudioSource::Fm)
{
}

// uses-cert: stamp GOLD 4868-D9ED-CBEB-D445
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

// uses-cert: stamp GOLD 8B40-48EA-78DA-12CD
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

// uses-cert: stamp GOLD DCD5-85A4-7D37-4AF4
AudioSource SourceSelector::current() const noexcept
{
    return keeper_.current();
}

// uses-cert: stamp GOLD 3A97-8E46-F836-7834
AudioSource SourceSelector::lastRadio() const noexcept
{
    return keeper_.lastRadio();
}

// uses-cert: stamp GOLD 7CFF-AC98-FB8F-8213
void SourceSelector::refreshPower()
{
    const std::uint32_t cycles = ports_.analog.powerCycles();
    if (cycles != powerCycle_) {
        powerCycle_ = cycles;
        keeper_.expire();
    }
}

// uses-cert: stamp GOLD C9CC-8E46-61CA-9971
std::expected<void, SourceError> SourceSelector::switchTo(AudioSource target)
{
    if (!gate_.close()) {
        // The mute failure is what is reported: a failed reopening leaves
        // the output MaybeMuted and is retried later.
        static_cast<void>(gate_.open());
        return std::unexpected(SourceError::MuteFailed);
    }
    ports_.wait.wait(kSourceMuteSettleMs);
    const auto routed = keeper_.route(target);
    const auto opened = gate_.open();
    if (!routed) {
        return routed;
    }
    return opened;
}

}  // namespace svc
