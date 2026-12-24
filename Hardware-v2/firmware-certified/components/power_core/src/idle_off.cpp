// uses-cert: stamp-file GOLD 44E8-5E38-CC7D-40F2
/// @file
/// The idle switch-off rule and its times.
#include "power/idle_off.hpp"

namespace power {

namespace {

/// Whether someone hears the radio.
// uses-cert: stamp GOLD EB92-7ADB-2DE9-CB3E
bool heard(const IdleInputs& inputs) noexcept
{
    const ListeningReadings& now = inputs.readings;
    // A module that says nothing never gets the radio switched off.
    if (now.speaker == SpeakerState::Unknown) {
        return true;
    }
    return now.output == OutputMode::Open &&
        now.speaker == SpeakerState::Listening;
}

/// Time from the mark to now; a clock gone back moves the mark to now.
// uses-cert: stamp GOLD 4087-20AF-F12F-7971
core::Delay<core::ms> elapsed(
    std::optional<core::Instant<core::ms>>& mark,
    core::Instant<core::ms> now) noexcept
{
    if (!mark || now < *mark) {
        mark = now;
    }
    return now - *mark;
}

}  // namespace

// uses-cert: stamp GOLD BD8A-C334-19BF-E38D
ListeningState judgeListening(const IdleInputs& inputs) noexcept
{
    if (inputs.readings.analog == AnalogState::Off) {
        return ListeningState::Off;
    }
    if (inputs.readings.analog == AnalogState::Settling) {
        return ListeningState::Starting;
    }
    return heard(inputs) ? ListeningState::Listening : ListeningState::Idle;
}

// uses-cert: stamp GOLD 44E5-AA25-BFCC-965B
IdleVerdict decideIdle(const IdleInputs& inputs) noexcept
{
    const bool due = inputs.rule == IdleOffRule::Enabled &&
        judgeListening(inputs) == ListeningState::Idle &&
        inputs.readings.supply == SupplyKind::Battery &&
        inputs.idleFor >= kIdleOffDelay;
    return due ? IdleVerdict::SwitchOff : IdleVerdict::Keep;
}

// uses-cert: stamp GOLD B86C-584E-4909-B114
void IdleOffPolicy::observe(
    const ListeningReadings& readings, core::Instant<core::ms> now)
{
    IdleInputs inputs{readings, core::Delay<core::ms>{0}, rule_};
    step_ = {judgeListening(inputs), IdleVerdict::Keep};
    if (rule_ == IdleOffRule::Disabled ||
        step_.state != ListeningState::Idle ||
        readings.supply == SupplyKind::Usb) {
        restart();
        return;
    }
    // Once for each idle period: a switch-off asked is not asked again.
    if (asked_ == IdleVerdict::SwitchOff) {
        return;
    }
    inputs.idleFor = idleFor(now);
    asked_ = decideIdle(inputs);
    step_.verdict = asked_;
}

// uses-cert: stamp GOLD 5602-0218-2E45-D3D4
std::optional<core::Delay<core::ms>> IdleOffPolicy::remaining(
    core::Instant<core::ms> now) const noexcept
{
    if (!idleSince_ || asked_ == IdleVerdict::SwitchOff) {
        return std::nullopt;
    }
    const core::Delay<core::ms> gone = now - *idleSince_;
    return gone < kIdleOffDelay ? kIdleOffDelay - gone
                                : core::Delay<core::ms>{0};
}

// uses-cert: stamp GOLD 535C-0DB5-43C7-D29A
void IdleOffPolicy::restart() noexcept
{
    idleSince_.reset();
    asked_ = IdleVerdict::Keep;
}

// uses-cert: stamp GOLD 17A5-614F-71CB-DA60
core::Delay<core::ms> IdleOffPolicy::idleFor(
    core::Instant<core::ms> now) noexcept
{
    return elapsed(idleSince_, now);
}

}  // namespace power
