// uses-cert: stamp-file GOLD E7D4-BFB6-B16C-5B6A
/// @file
/// The services as main/ composes them, over a fake board: DSP ports, tuner,
/// NVS, delay and clock. Every command is written down in one log.
#pragma once

#include "net_api/fake_mixer.hpp"

#include <gtest/gtest.h>

#include <expected>
#include <optional>
#include <string>
#include <vector>

#include "api/audio_control.hpp"
#include "api/tuner_control.hpp"
#include "boot/delay.hpp"
#include "boot_shell/fake_esp_nvs_api.hpp"
#include "core/monotonic_clock.hpp"
#include "main_glue/main_glue_constants.hpp"
#include "services_wiring.hpp"

namespace glue_test {

using Log = std::vector<std::string>;

/// The level as the log writes it.
// uses-cert: stamp GOLD 0BA1-15E3-F86C-4AA1
inline std::string levelText(core::VolumeLevel volume)
{
    return std::to_string(volume.value().value());
}

/// The source ports of the DSP and the analog supply.
// uses-cert: stamp GOLD 3864-A965-9BA7-613A
class FakeDsp final : public svc::ISourceRoute,
                      public svc::IMute,
                      public svc::IVolume,
                      public svc::IAnalogStatus {
public:
    /// Writes into the log, which must outlive the fake.
    // uses-cert: stamp GOLD F742-5B69-129C-2A67
    explicit FakeDsp(Log& log) : log_(log) {}

    /// Logs the source.
    // uses-cert: stamp GOLD C096-57C4-8387-A8E7
    std::expected<void, svc::SourceError> route(
        svc::AudioSource source) override
    {
        log_.push_back("route " +
                       std::to_string(static_cast<int>(source)));
        return {};
    }

    /// Logs the mute.
    // uses-cert: stamp GOLD 12C2-56D9-8B4F-B412
    std::expected<void, svc::SourceError> mute() override
    {
        log_.emplace_back("mute");
        return {};
    }

    /// Logs the unmute.
    // uses-cert: stamp GOLD 70E2-2E30-3249-57EC
    std::expected<void, svc::SourceError> unmute() override
    {
        log_.emplace_back("unmute");
        return {};
    }

    /// NotReady for as many calls as the DSP still needs to run.
    // uses-cert: stamp GOLD 154C-B937-9923-A36D
    std::expected<void, svc::VolumeError> setVolume(
        core::VolumeLevel volume) override
    {
        if (startingCalls > 0) {
            --startingCalls;
            return std::unexpected(svc::VolumeError::NotReady);
        }
        log_.push_back("volume " + levelText(volume));
        return {};
    }

    /// As set by the test.
    // uses-cert: stamp GOLD 726C-E5B1-F9AA-4F52
    bool analogOn() const override { return on; }

    /// The first power-on.
    // uses-cert: stamp GOLD D0A4-C22A-54D1-1DB4
    core::PowerEpoch powerEpoch() const override
    {
        return core::PowerEpoch::first().next();
    }

    /// Whether the supply is on.
    bool on{false};
    /// Volume calls still answered NotReady.
    int startingCalls{0};

private:
    Log& log_;
};

/// What the fake tuner answers.
// uses-cert: stamp GOLD 3A77-3EF8-EB9B-7954
struct TunerScript {
    /// Failure of every tune, when set.
    std::optional<api::PortFailure> tuneFailure;
    /// Failure of every play, when set.
    std::optional<api::PortFailure> playFailure;
    /// No radio attached yet: every call answers Unavailable.
    bool absent{false};
    /// Tunes outlast the wait of their caller: Timeout, and the radio
    /// gets there only when the test lands it.
    bool slow{false};
    /// What status() says.
    api::TunerStatusView now{};
};

/// The radio behind the tuner port.
// uses-cert: stamp GOLD 83B5-0D18-3B07-465A
class FakeTuner final : public api::ITunerControl {
public:
    /// Writes into the log, which must outlive the fake.
    // uses-cert: stamp GOLD 816E-3624-2834-3EAE
    explicit FakeTuner(Log& log) : log_(log) {}

    /// The scripted state.
    // uses-cert: stamp GOLD 6EEA-2BBC-E1C9-F8DF
    std::expected<api::TunerStatusView, api::PortFailure> status()
        const override
    {
        if (script.absent) {
            return std::unexpected(api::PortFailure::Unavailable);
        }
        return script.now;
    }

    /// Ends the slow tune last asked: the state moves to it.
    // uses-cert: stamp GOLD 5D8B-6800-8582-92FC
    void land() { settle(asked_); }

    /// Logs and, when it works, moves the state to the request.
    // uses-cert: stamp GOLD 32A3-BDEF-4BE9-BDB1
    std::expected<api::TunerStatusView, api::PortFailure> tune(
        const api::TuneRequest& request) override
    {
        if (script.absent) {
            return std::unexpected(api::PortFailure::Unavailable);
        }
        note(request);
        if (const auto failure = tuneFailed()) {
            return std::unexpected(*failure);
        }
        settle(request);
        return script.now;
    }

    /// Logs the service.
    // uses-cert: stamp GOLD 832D-C7CC-C65A-7C34
    std::expected<void, api::PortFailure> play(
        const api::PlayRequest& request) override
    {
        log_.push_back("play " + std::to_string(request.serviceId));
        if (script.playFailure) {
            return std::unexpected(*script.playFailure);
        }
        return {};
    }

    /// Always the FM station of the tests.
    // uses-cert: stamp GOLD 423E-7526-B428-0476
    std::expected<core::Frequency<core::kHz>, api::PortFailure> seek(
        api::SeekDirection, core::Delay<core::ms>) override
    {
        return core::Frequency<core::kHz>{kFmKhz};
    }

    /// No list.
    std::expected<std::vector<api::DabServiceView>, api::PortFailure>
    // uses-cert: stamp GOLD 6BBE-293B-66B8-D007
    services() const override
    {
        return std::vector<api::DabServiceView>{};
    }

    /// What it answers, open to the test.
    TunerScript script;

private:
    /// Logs the request and keeps it for a landing.
    // uses-cert: stamp GOLD 842B-D4E3-99BD-E1CA
    void note(const api::TuneRequest& request)
    {
        log_.push_back(tuneLine(request));
        asked_ = request;
    }

    /// Why a tune that reached the radio fails, if it does.
    // uses-cert: stamp GOLD 1AD0-D772-6F90-2C2B
    std::optional<api::PortFailure> tuneFailed() const
    {
        if (script.slow) {
            return api::PortFailure::Timeout;
        }
        return script.tuneFailure;
    }

    // uses-cert: stamp GOLD 5E75-B4D0-B5A3-105E
    static std::string tuneLine(const api::TuneRequest& request)
    {
        if (request.band == api::TunerBand::Fm) {
            return "tune fm " + std::to_string(request.frequencyKhz);
        }
        return "tune dab " + std::to_string(request.freqIndex);
    }

    // uses-cert: stamp GOLD 4BF9-0C6D-26B6-883E
    void settle(const api::TuneRequest& request)
    {
        script.now.booted = true;
        script.now.band = request.band;
        script.now.dab.reset();
        if (request.band == api::TunerBand::Dab) {
            script.now.dab.emplace();
            script.now.dab->signal.freqIndex = request.freqIndex;
        }
    }

    Log& log_;
    api::TuneRequest asked_{};
};

/// The audio port of the HTTP layer over a DSP that accepts everything.
// uses-cert: stamp GOLD 9BF1-A526-D03C-0327
class FakeAudio final : public api::IAudioControl {
public:
    /// The profile last applied.
    // uses-cert: stamp GOLD 8EFF-6127-3AE7-BC63
    std::expected<api::AudioProfileView, api::PortFailure> profile()
        const override
    {
        return now;
    }

    /// Keeps it, unless told to refuse.
    // uses-cert: stamp GOLD CF20-B86C-AE71-2CF1
    std::expected<void, api::PortFailure> apply(
        const api::AudioProfileView& profile) override
    {
        if (failure) {
            return std::unexpected(*failure);
        }
        now = profile;
        return {};
    }

    /// The state of the chip.
    api::AudioProfileView now{};
    /// Failure of every apply, when set.
    std::optional<api::PortFailure> failure;
};

/// Time moved by the test.
// uses-cert: stamp GOLD D04C-9E01-3F22-BF5F
class FakeUptime final : public core::IMonotonicClock {
public:
    /// The time set.
    // uses-cert: stamp GOLD 3973-5417-32E0-47C1
    core::Instant<core::ms> now() const override { return time; }

    /// Now.
    core::Instant<core::ms> time{core::Delay<core::ms>{0}};
};

/// A delay that does not wait.
// uses-cert: stamp GOLD 5032-2CF5-FFEA-B9EF
class NoDelay final : public boot::IDelay {
public:
    /// Returns at once.
    // uses-cert: stamp GOLD 6248-0AFE-AAB0-953F
    void wait(core::Delay<core::ms>) override {}
};

/// The fake board, which outlives a restart of the services.
// uses-cert: stamp GOLD 8F34-63B5-8AE1-94F5
struct Board {
    Log log;
    boot_shell_test::FakeEspNvsApi nvs;
    FakeDsp dsp{log};
    FakeTuner tuner{log};
    FakeAudio audio;
    FakeUptime clock;
    NoDelay delay;
};

/// The services and the ports of the routes over the board, loaded as at a
/// start.
// uses-cert: stamp GOLD 2308-80E1-6A25-DCD6
struct Radio {
    /// Composes and loads.
    // uses-cert: stamp GOLD E9F1-6B32-8468-E60E
    explicit Radio(Board& fake)
        : board(fake),
          side({fake.nvs, fake.dsp, fake.dsp, fake.dsp, fake.dsp, fake.tuner,
                fake.delay}),
          ports({fake.tuner, fake.audio, side, fake.clock, mixer})
    {
        static_cast<void>(firmware::loadServices(side));
    }

    /// Runs the services loop for that many rounds.
    // uses-cert: stamp GOLD E0E5-B511-4346-14B8
    void run(int rounds)
    {
        for (int round = 0; round < rounds; ++round) {
            side.jobs.list.tick(board.clock.time);
            board.clock.time = board.clock.time + kRound;
        }
    }

    /// Times the line is in the log.
    // uses-cert: stamp GOLD 350A-5B58-9AFF-893F
    int count(const std::string& line) const
    {
        int found = 0;
        for (const std::string& each : board.log) {
            found += each == line ? 1 : 0;
        }
        return found;
    }

    Board& board;
    firmware::ServicesSide side;
    /// The mixer behind the recording port.
    api_test::FakeMixer mixer;
    firmware::ListenerPorts ports;
};

/// The log without the steps of the resume ramp: the volumes above the
/// start-up one, which resume_ramp_tests follows.
// uses-cert: stamp GOLD A2C7-2352-DD31-2B81
inline Log withoutRamp(const Log& log)
{
    const std::string prefix = "volume ";
    Log kept;
    for (const std::string& line : log) {
        const bool step = line.starts_with(prefix) &&
            std::stoi(line.substr(prefix.size())) >
                kCeiling.value().value();
        if (!step) {
            kept.push_back(line);
        }
    }
    return kept;
}

/// The play of the DAB station of the tests.
// uses-cert: stamp GOLD FF53-DFA7-EF15-3249
inline std::string playLine()
{
    return "play " + std::to_string(kService);
}

/// The tune of its ensemble.
// uses-cert: stamp GOLD 51C0-9172-F3A0-7010
inline std::string ensembleLine()
{
    return "tune dab " + std::to_string(kEnsemble);
}

/// The listener plays the DAB station at a loud volume, and the state is
/// written.
// uses-cert: stamp GOLD 8C41-7F38-2E86-9599
inline void chooseDab(Board& board)
{
    board.dsp.on = true;
    Radio radio(board);
    radio.run(kRoundsNotReady);
    api::TuneRequest tune{.band = api::TunerBand::Dab};
    tune.freqIndex = kEnsemble;
    ASSERT_TRUE(radio.ports.tuner.tune(tune));
    ASSERT_TRUE(radio.ports.tuner.play(
        {kService, kComponent}));
    api::AudioProfileView profile{};
    profile.master = {kLoudDb, kLoudDb};
    ASSERT_TRUE(radio.ports.audio.apply(profile));
    radio.run(kManyRounds);
}

/// Unplugged and plugged in: supply off, radio cold, log empty.
// uses-cert: stamp GOLD 60B3-2C5C-77F6-9560
inline void powerAgain(Board& board)
{
    board.dsp.on = false;
    board.tuner.script.now = {};
    board.log.clear();
}

}  // namespace glue_test
