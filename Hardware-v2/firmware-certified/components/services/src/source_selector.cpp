// uses-cert: stamp-file GOLD D009-3431-3B79-4ACE
/// @file
/// Change of the audio source.

#include "svc/source_selector.hpp"

#include "svc/source_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 18D6-955B-B2E7-EFAD
SourceSelector::SourceSelector(SourcePorts ports, AudioSource initial)
    : ports_(ports), gate_(ports.mute), keeper_(ports.route, initial)
{
}

// uses-cert: stamp GOLD 7622-E3E3-37EA-576D
std::expected<void, SourceError> SourceSelector::select(AudioSource source)
{
    if (!ports_.analog.analogOn()) {
        return std::unexpected(SourceError::AnalogOff);
    }
    refreshPower();
    if (keeper_.holds(source)) {
        return gate_.openIfLeftMuted();
    }
    return switchTo(source);
}

// uses-cert: stamp GOLD A012-E38B-BA56-832A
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

// uses-cert: stamp GOLD 3BF9-BB4C-FCDF-A6AD
AudioSource SourceSelector::current() const noexcept
{
    return keeper_.current();
}

// uses-cert: stamp GOLD 222D-FB2C-7A45-3B4E
void SourceSelector::refreshPower()
{
    const std::uint32_t cycles = ports_.analog.powerCycles();
    if (cycles != powerCycle_) {
        powerCycle_ = cycles;
        keeper_.expire();
    }
}

// uses-cert: stamp GOLD 0018-A390-7C1B-3F05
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
