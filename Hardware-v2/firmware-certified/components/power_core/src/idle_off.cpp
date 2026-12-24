// uses-cert: stamp-file GOLD F4C2-E55B-3381-67F3
/// @file
/// The idle switch-off rule and its times.
#include "power/idle_off.hpp"

namespace power {

namespace {

/// Whether someone hears the radio.
// uses-cert: stamp GOLD AF51-3432-422A-02AB
bool heard(const IdleInputs& inputs) noexcept
{
    const ListeningReadings& now = inputs.readings;
    if (now.output == OutputMode::Standby) {
        return false;
    }
    if (now.supply == SupplyKind::Battery &&
        inputs.toslink == ToslinkRule::Listening) {
        return true;
    }
    if (now.speaker == SpeakerState::Unknown) {
        return inputs.sinceOn < kListenGrace;
    }
    return now.speaker == SpeakerState::Listening;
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

// uses-cert: stamp GOLD 8381-B203-4064-B190
IdleVerdict decideIdle(const IdleInputs& inputs) noexcept
{
    const bool due = judgeListening(inputs) == ListeningState::Idle &&
        inputs.readings.supply == SupplyKind::Battery &&
        inputs.idleFor >= kIdleOffDelay;
    return due ? IdleVerdict::SwitchOff : IdleVerdict::Keep;
}

// uses-cert: stamp GOLD 08A4-2737-E587-E6DB
void IdleOffPolicy::observe(
    const ListeningReadings& readings, core::Instant<core::ms> now)
{
    IdleInputs inputs{readings, sinceOn(readings.analog, now),
                      core::Delay<core::ms>{0}};
    step_ = {judgeListening(inputs), IdleVerdict::Keep};
    if (step_.state != ListeningState::Idle ||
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

// uses-cert: stamp GOLD 7C81-96CE-9B9D-308B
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

// uses-cert: stamp GOLD B73B-C717-52E7-71CD
void IdleOffPolicy::restart() noexcept
{
    idleSince_.reset();
    asked_ = IdleVerdict::Keep;
}

// uses-cert: stamp GOLD C7AD-52EA-CC54-39AE
core::Delay<core::ms> IdleOffPolicy::sinceOn(
    AnalogState analog, core::Instant<core::ms> now) noexcept
{
    if (analog == AnalogState::Off) {
        onSince_.reset();
        return core::Delay<core::ms>{0};
    }
    return elapsed(onSince_, now);
}

// uses-cert: stamp GOLD 81BE-8122-174C-DE92
core::Delay<core::ms> IdleOffPolicy::idleFor(
    core::Instant<core::ms> now) noexcept
{
    return elapsed(idleSince_, now);
}

}  // namespace power
