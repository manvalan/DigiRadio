// uses-cert: stamp-file GOLD 5ED5-1008-88A4-9900
/// @file
/// The idle switch-off over its readings.
#include "composition/idle_off_keeper.hpp"

#include <array>
#include <utility>

namespace composition {

namespace {

/// The speaker states in the order of svc::SpeakerListening.
constexpr std::array kSpeakerStates{
    power::SpeakerState::Unknown, power::SpeakerState::NoSpeaker,
    power::SpeakerState::Linked, power::SpeakerState::Listening,
    power::SpeakerState::Paused};

static_assert(std::to_underlying(svc::SpeakerListening::Paused) + 1 ==
                  kSpeakerStates.size(),
              "one power state for each speaker state");

/// The speaker state in the terms of the power rule.
// uses-cert: stamp GOLD DC59-34B0-2FC5-3E49
power::SpeakerState speakerOf(svc::SpeakerListening said) noexcept
{
    return kSpeakerStates[std::to_underlying(said)];
}

/// Battery only when the charger says nothing feeds the board.
// uses-cert: stamp GOLD E83B-6BC6-EC0E-9343
power::SupplyKind supplyOf(const power::PowerStatus& status) noexcept
{
    if (!status.reading) {
        return power::SupplyKind::Usb;
    }
    const power::InputSource source = status.reading->status.source;
    const bool unfed = source == power::InputSource::None ||
        source == power::InputSource::Otg;
    return unfed ? power::SupplyKind::Battery : power::SupplyKind::Usb;
}

}  // namespace

// uses-cert: stamp GOLD 6D5D-F141-5DCB-7274
IdleOffKeeper::IdleOffKeeper(
    const IdleSensors& sensors, QuietSequence& quiet) noexcept
    : sensors_{sensors}, quiet_{quiet}, policy_{sensors.rule}
{
}

// uses-cert: stamp GOLD 23BC-F253-EFDF-618A
void IdleOffKeeper::tick(core::Instant<core::ms> now)
{
    const power::ListeningReadings readings = read(now);
    const std::lock_guard held{mutex_};
    if (quiet_.stopping()) {
        state_ = power::ListeningState::Stopping;
        return;
    }
    noteOtherOff(readings.analog);
    judge(readings, now);
}

// uses-cert: stamp GOLD 56D8-15F5-A519-6D2E
power::ListeningView IdleOffKeeper::view(core::Instant<core::ms> now) const
{
    const std::lock_guard held{mutex_};
    if (quiet_.stopping()) {
        return {power::ListeningState::Stopping, std::nullopt,
                quiet_.lastOff()};
    }
    return {state_, policy_.remaining(now), quiet_.lastOff()};
}

// uses-cert: stamp GOLD 2BCB-2966-54E9-274C
power::ListeningReadings IdleOffKeeper::read(
    core::Instant<core::ms> now) const
{
    return {sensors_.control.state(now).state,
            speakerOf(sensors_.speaker.state()),
            sensors_.output.held() ? power::OutputMode::Standby
                                   : power::OutputMode::Open,
            supplyOf(sensors_.power.latest())};
}

// uses-cert: stamp GOLD 2222-BA49-99C5-3057
void IdleOffKeeper::noteOtherOff(power::AnalogState analog)
{
    const bool wentOff = analog == power::AnalogState::Off &&
        state_ != power::ListeningState::Off &&
        state_ != power::ListeningState::Stopping;
    if (!wentOff) {
        return;
    }
    if (sensors_.battery.holdsAnalog()) {
        quiet_.note(power::OffCause::BatteryCritical);
    } else if (sensors_.update.inProgress()) {
        quiet_.note(power::OffCause::Ota);
    }
}

// uses-cert: stamp GOLD 13FD-C813-E5A9-F7BF
void IdleOffKeeper::judge(
    const power::ListeningReadings& readings, core::Instant<core::ms> now)
{
    restartOnPlay();
    policy_.observe(readings, now);
    const power::IdleStep step = policy_.step();
    state_ = step.state;
    if (step.verdict == power::IdleVerdict::SwitchOff) {
        // The channel is read for a person's stop only.
        quiet_.begin(
            {power::OffCause::Idle, commands::Channel::Http, seen_}, now);
    }
}

// uses-cert: stamp GOLD CB1A-7C90-7DFB-38AB
void IdleOffKeeper::restartOnPlay()
{
    const PlayCount plays = quiet_.plays();
    if (plays != seen_) {
        seen_ = plays;
        policy_.restart();
    }
}

}  // namespace composition
