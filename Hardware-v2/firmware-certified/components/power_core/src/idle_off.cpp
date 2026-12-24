// uses-cert: stamp-file GOLD 64D6-B7A9-3A4E-2547
/// @file
/// The idle switch-off rule and its times.
#include "power/idle_off.hpp"

namespace power {

namespace {

/// Whether someone hears the radio.
// uses-cert: stamp GOLD 4036-DFF8-1288-1650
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
// uses-cert: stamp GOLD FEBC-627E-207B-9E9C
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

// uses-cert: stamp GOLD 259E-54B2-4CB7-9919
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

// uses-cert: stamp GOLD 3120-0318-003A-24B6
IdleVerdict decideIdle(const IdleInputs& inputs) noexcept
{
    const bool due = inputs.rule == IdleOffRule::Enabled &&
        judgeListening(inputs) == ListeningState::Idle &&
        inputs.readings.supply == SupplyKind::Battery &&
        inputs.idleFor >= kIdleOffDelay;
    return due ? IdleVerdict::SwitchOff : IdleVerdict::Keep;
}

// uses-cert: stamp GOLD FC9A-16B1-32FF-148A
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

// uses-cert: stamp GOLD D5A4-826C-9C5D-310C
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

// uses-cert: stamp GOLD F34C-7724-444B-2E8A
void IdleOffPolicy::restart() noexcept
{
    idleSince_.reset();
    asked_ = IdleVerdict::Keep;
}

// uses-cert: stamp GOLD E981-B162-425B-75D0
core::Delay<core::ms> IdleOffPolicy::idleFor(
    core::Instant<core::ms> now) noexcept
{
    return elapsed(idleSince_, now);
}

}  // namespace power
