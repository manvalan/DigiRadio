// uses-cert: stamp-file GOLD 8334-38CA-FD0E-8BB2
/// @file
/// Fakes of every port of the wake sequence. They note the calls, in order,
/// in one log.
#pragma once

#include <expected>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "alarm_wake_test_constants.hpp"
#include "core/unit_ranges.hpp"
#include "svc/alarm_wake_ports.hpp"
#include "svc/listener_choice.hpp"
#include "svc/resume_ramp.hpp"
#include "svc/source_control.hpp"
#include "svc/tune_target_port.hpp"

namespace alarm_test {

/// The calls, oldest first.
using Calls = std::vector<std::string>;

/// The whole decibels of a level, as the log writes them.
// uses-cert: stamp GOLD C681-DF71-9C84-C48E
inline std::string dbText(core::VolumeLevel level)
{
    const auto db = core::truncateTo<core::dB>(level.value());
    return std::to_string(db.value());
}

/// The supply, scripted by its public members.
// uses-cert: stamp GOLD ABA8-58C4-3EC3-41F7
class FakeWakeSupply final : public svc::IWakeSupply {
public:
    /// The log must outlive the supply.
    // uses-cert: stamp GOLD 1B5C-93A7-1E24-D54C
    explicit FakeWakeSupply(Calls& log) : log_(log) {}

    svc::WakeSupplyState power{svc::WakeSupplyState::On};
    std::optional<svc::WakeSupplyRefusal> refusal;
    /// Whether switching on fails.
    std::optional<svc::WakeSupplyError> powerFailure;
    /// Where a switch-on leaves the supply.
    svc::WakeSupplyState raised{svc::WakeSupplyState::On};
    /// How many releases fail before one goes through.
    int releaseFailures{0};

    /// As scripted.
    // uses-cert: stamp GOLD 6C8D-B95C-FDFF-CAD8
    svc::WakeSupplyState state() const override { return power; }

    /// As scripted.
    // uses-cert: stamp GOLD 7401-5AA5-EFED-F502
    std::expected<void, svc::WakeSupplyRefusal> mayPowerOn(
        core::Instant<core::ms>) const override
    {
        log_.emplace_back("supply.may");
        if (refusal) {
            return std::unexpected(*refusal);
        }
        return {};
    }

    /// Raises the supply, unless scripted to fail.
    // uses-cert: stamp GOLD 1F33-E52F-41CA-464F
    std::expected<void, svc::WakeSupplyError> powerOn(
        core::Instant<core::ms>) override
    {
        log_.emplace_back("supply.on");
        if (powerFailure) {
            return std::unexpected(*powerFailure);
        }
        power = raised;
        return {};
    }

    /// Lowers the supply, unless scripted to fail.
    // uses-cert: stamp GOLD E17D-6BEC-68BE-0802
    std::expected<void, svc::WakeSupplyError> release() override
    {
        log_.emplace_back("supply.release");
        if (releaseFailures > 0) {
            --releaseFailures;
            return std::unexpected(svc::WakeSupplyError::Failed);
        }
        power = svc::WakeSupplyState::Off;
        return {};
    }

    /// Noted; the supply stays as it is.
    // uses-cert: stamp GOLD 9928-F917-BDC5-3F7D
    void handOver() noexcept override { log_.emplace_back("supply.handOver"); }

private:
    Calls& log_;
};

/// What the DSP published, as the test sets it.
// uses-cert: stamp GOLD D097-827E-4B01-E832
class FakeWakeSound final : public svc::IWakeSound {
public:
    bool running{true};
    std::optional<core::VolumeLevel> level{kChosenVolume};
    std::set<svc::WakeHold> held;

    /// As scripted.
    // uses-cert: stamp GOLD C265-B537-6457-8EB8
    bool ready() const override { return running; }

    /// Whether the reason is among the scripted ones.
    // uses-cert: stamp GOLD 7332-F898-31D0-D005
    bool holds(svc::WakeHold reason) const override
    {
        return held.contains(reason);
    }

    /// As scripted.
    // uses-cert: stamp GOLD CC30-9024-66C6-B99C
    std::optional<core::VolumeLevel> volume() const override
    {
        return level;
    }
};

/// The volume, the wake, the standby and the ramp of the resume. It is also
/// a recorder of choices, so that a test sees that no alarm ever asks it.
// uses-cert: stamp GOLD 89A5-C5FE-FB56-ABB3
class FakeWakeOutput final : public svc::IVolume,
                             public svc::IChosenVolume,
                             public svc::IAlarmWake,
                             public svc::IStandby,
                             public svc::IResumeRamp,
                             public svc::IListenerChoice {
public:
    /// Log and sound must outlive the output.
    // uses-cert: stamp GOLD 01DD-3DCE-AB13-27DA
    FakeWakeOutput(Calls& log, FakeWakeSound& sound)
        : log_(log), sound_(sound) {}

    std::optional<svc::WakeRefusal> refusal;
    std::optional<svc::VolumeError> volumeFailure;
    /// Whether taking the standby fails.
    std::optional<svc::SourceError> standbyFailure;

    /// Sets the published volume, unless scripted to fail.
    // uses-cert: stamp GOLD D370-6CAA-40BA-7F3A
    std::expected<void, svc::VolumeError> setVolume(
        core::VolumeLevel volume) override
    {
        log_.push_back("volume " + dbText(volume));
        if (volumeFailure) {
            return std::unexpected(*volumeFailure);
        }
        sound_.level = volume;
        return {};
    }

    /// The choice of the listener.
    // uses-cert: stamp GOLD 8BF1-00F0-AF11-729D
    core::VolumeLevel volume() const override { return kChosenVolume; }

    /// Noted.
    // uses-cert: stamp GOLD 74EC-3A4B-9A74-D103
    std::expected<void, svc::PlaybackError> chooseStation(
        const svc::TuneTarget&, core::Instant<core::ms>) override
    {
        log_.emplace_back("choice.station");
        return {};
    }

    /// Noted.
    // uses-cert: stamp GOLD 192A-115D-7221-CFBE
    std::expected<void, svc::PlaybackError> chooseVolume(
        core::VolumeLevel, core::Instant<core::ms>) override
    {
        log_.emplace_back("choice.volume");
        return {};
    }

    /// Noted.
    // uses-cert: stamp GOLD 2F07-44DD-51AD-70D9
    std::expected<void, svc::PlaybackError> chooseSource(
        svc::AudioSource, core::Instant<core::ms>) override
    {
        log_.emplace_back("choice.source");
        return {};
    }

    /// Lifts the standby, unless scripted to refuse.
    // uses-cert: stamp GOLD 6B00-13A4-937B-A3EA
    std::expected<void, svc::WakeRefusal> wake() override
    {
        log_.emplace_back("wake");
        if (refusal) {
            return std::unexpected(*refusal);
        }
        sound_.held.erase(svc::WakeHold::Standby);
        return {};
    }

    /// Takes the standby.
    // uses-cert: stamp GOLD 121F-0D6C-8FFA-61D9
    std::expected<void, svc::SourceError> enter() override
    {
        log_.emplace_back("standby.enter");
        if (standbyFailure) {
            return std::unexpected(*standbyFailure);
        }
        sound_.held.insert(svc::WakeHold::Standby);
        return {};
    }

    /// Ends the standby.
    // uses-cert: stamp GOLD 8C3A-D8DD-049A-9EDA
    std::expected<void, svc::SourceError> leave() override
    {
        log_.emplace_back("standby.leave");
        sound_.held.erase(svc::WakeHold::Standby);
        return {};
    }

    /// Noted.
    // uses-cert: stamp GOLD 0D92-8808-86C0-A748
    void arm() override { log_.emplace_back("ramp.arm"); }

    /// Noted.
    // uses-cert: stamp GOLD 1F29-FC8D-7DE2-5848
    void start(core::VolumeLevel) override
    {
        log_.emplace_back("ramp.start");
    }

    /// Noted.
    // uses-cert: stamp GOLD 1F9E-FC17-8807-5F4E
    void cancel() override { log_.emplace_back("ramp.cancel"); }

private:
    Calls& log_;
    FakeWakeSound& sound_;
};

/// The source selection and the tuner.
// uses-cert: stamp GOLD 03C4-D423-38D9-CC7B
class FakeWakeRadio final : public svc::ISourceSelect,
                            public svc::ITuneTarget {
public:
    /// The log must outlive the radio.
    // uses-cert: stamp GOLD 5209-88AA-22A9-6A9C
    explicit FakeWakeRadio(Calls& log) : log_(log) {}

    std::optional<svc::SourceError> selectFailure;
    std::optional<svc::TuneError> tuneFailure;

    /// Notes the source and takes it, unless scripted to fail.
    // uses-cert: stamp GOLD E653-1F4D-CE9F-C649
    std::expected<void, svc::SourceError> select(
        svc::AudioSource source) override
    {
        log_.push_back(std::string{"select "}
                       + kSourceNames.at(std::to_underlying(source)));
        if (selectFailure) {
            return std::unexpected(*selectFailure);
        }
        source_ = source;
        return {};
    }

    /// The source taken last.
    // uses-cert: stamp GOLD D456-0778-D5FC-88BA
    svc::AudioSource current() const noexcept override { return source_; }

    /// Always FM.
    // uses-cert: stamp GOLD A9DB-CD7F-61EF-289B
    svc::AudioSource lastRadio() const noexcept override
    {
        return svc::AudioSource::Fm;
    }

    /// Notes the tuning.
    // uses-cert: stamp GOLD 0F2E-A943-D1BF-B5A6
    std::expected<void, svc::TuneError> tune(const svc::TuneTarget&) override
    {
        return noted("tune");
    }

    /// Notes the rejoin, which the alarm must not ask: it tunes.
    // uses-cert: stamp GOLD FCFE-CBEE-374E-95A8
    std::expected<void, svc::TuneError> rejoin(
        const svc::TuneTarget&) override
    {
        return noted("rejoin");
    }

private:
    /// Logs the call and fails as scripted.
    // uses-cert: stamp GOLD 0151-D0A6-8B14-BEDC
    std::expected<void, svc::TuneError> noted(const char* call)
    {
        log_.emplace_back(call);
        if (tuneFailure) {
            return std::unexpected(*tuneFailure);
        }
        return {};
    }

    Calls& log_;
    svc::AudioSource source_{svc::AudioSource::Fm};
};

}  // namespace alarm_test
