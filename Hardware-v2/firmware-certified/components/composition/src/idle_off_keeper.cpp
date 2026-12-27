// uses-cert: stamp-file GOLD DC0D-AEC6-6F13-07D2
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
// uses-cert: stamp GOLD 6F89-95E2-A1B3-1624
power::SpeakerState speakerOf(svc::SpeakerListening said) noexcept
{
    return kSpeakerStates[std::to_underlying(said)];
}

/// Battery only when the charger says nothing feeds the board.
// uses-cert: stamp GOLD 69F6-BD85-B23D-0CD4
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

// uses-cert: stamp GOLD BA1A-9651-2D0B-B199
IdleOffKeeper::IdleOffKeeper(
    const IdleSensors& sensors, QuietSequence& quiet) noexcept
    : sensors_{sensors}, quiet_{quiet}, policy_{sensors.rule}
{
}

// uses-cert: stamp GOLD CF89-6393-9DB6-410F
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

// uses-cert: stamp GOLD 0140-8C28-4E88-678C
power::ListeningView IdleOffKeeper::view(core::Instant<core::ms> now) const
{
    const std::lock_guard held{mutex_};
    if (quiet_.stopping()) {
        return {power::ListeningState::Stopping, std::nullopt,
                quiet_.lastOff()};
    }
    return {state_, policy_.remaining(now), quiet_.lastOff()};
}

// uses-cert: stamp GOLD 9DE1-2A3A-C36C-07BA
power::ListeningReadings IdleOffKeeper::read(
    core::Instant<core::ms> now) const
{
    return {sensors_.control.state(now).state,
            speakerOf(sensors_.speaker.state()),
            sensors_.output.held() ? power::OutputMode::Standby
                                   : power::OutputMode::Open,
            supplyOf(sensors_.power.latest())};
}

// uses-cert: stamp GOLD F45F-D5B6-FD63-8F23
void IdleOffKeeper::noteOtherOff(power::AnalogState analog)
{
    const bool wentOff = analog == power::AnalogState::Off &&
        state_ != power::ListeningState::Off &&
        state_ != power::ListeningState::Stopping;
    if (wentOff) {
        nameOff();
    }
    seenOffs_ = quiet_.offs();
}

// uses-cert: stamp GOLD E63F-775A-4770-B8AD
void IdleOffKeeper::nameOff()
{
    if (sensors_.battery.holdsAnalog()) {
        quiet_.note(power::OffCause::BatteryCritical);
    } else if (quiet_.offs() == seenOffs_ && sensors_.update.inProgress()) {
        quiet_.note(power::OffCause::Ota);
    }
}

// uses-cert: stamp GOLD 78C8-FC21-605E-6153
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

// uses-cert: stamp GOLD BE5D-06EA-2644-F30E
void IdleOffKeeper::restartOnPlay()
{
    const PlayCount plays = quiet_.plays();
    if (plays != seen_) {
        seen_ = plays;
        policy_.restart();
    }
}

}  // namespace composition
