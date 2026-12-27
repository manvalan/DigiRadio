// uses-cert: stamp-file GOLD A3DC-763C-C3C0-F226
/// @file
/// The services as main/ composes them, over a fake board: DSP ports, tuner,
/// NVS and clock. Every command is written down in one log.
#pragma once

#include "dsp/audio_snapshot.hpp"
#include "net_api/fake_mixer.hpp"

#include <gtest/gtest.h>

#include <expected>
#include <optional>
#include <string>
#include <vector>

#include "api/audio_control.hpp"
#include "api/tuner_control.hpp"
#include "boot_shell/fake_esp_nvs_api.hpp"
#include "core/monotonic_clock.hpp"
#include "main_glue/main_glue_constants.hpp"
#include "services_wiring.hpp"

namespace glue_test {

using Log = std::vector<std::string>;

/// The level as the log writes it.
// uses-cert: stamp GOLD 5343-6478-5895-25C5
inline std::string levelText(core::VolumeLevel volume)
{
    return std::to_string(volume.value().value());
}

/// The source ports of the DSP and the analog supply.
// uses-cert: stamp GOLD CBC0-B2CB-2711-9110
class FakeDsp final : public svc::ISourceRoute,
                      public svc::IMute,
                      public svc::IVolume,
                      public svc::IAnalogStatus {
public:
    /// Writes into the log, which must outlive the fake.
    // uses-cert: stamp GOLD C206-F0E8-DA40-DF18
    explicit FakeDsp(Log& log) : log_(log) {}

    /// Logs the source.
    // uses-cert: stamp GOLD 3E63-8F98-D9D1-55C4
    std::expected<void, svc::SourceError> route(
        svc::AudioSource source) override
    {
        log_.push_back("route " +
                       std::to_string(static_cast<int>(source)));
        return {};
    }

    /// Logs the mute.
    // uses-cert: stamp GOLD 39CA-137C-437F-91AF
    std::expected<void, svc::SourceError> mute() override
    {
        log_.emplace_back("mute");
        return {};
    }

    /// Logs the unmute, which fails while the test says so.
    // uses-cert: stamp GOLD C74D-F4CD-728C-A9B0
    std::expected<void, svc::SourceError> unmute() override
    {
        log_.emplace_back("unmute");
        if (unmuteFails) {
            return std::unexpected(svc::SourceError::UnmuteFailed);
        }
        return {};
    }

    /// NotReady for as many calls as the DSP still needs to run.
    // uses-cert: stamp GOLD F54B-C584-7561-C01B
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
    // uses-cert: stamp GOLD 5E34-603E-37D6-8E74
    bool analogOn() const override { return on; }

    /// The first power-on.
    // uses-cert: stamp GOLD 1F1C-D2D2-28B4-BEE6
    core::PowerEpoch powerEpoch() const override
    {
        return core::PowerEpoch::first().next();
    }

    /// Whether the supply is on.
    bool on{false};
    /// Whether an unmute fails.
    bool unmuteFails{false};
    /// Volume calls still answered NotReady.
    int startingCalls{0};

private:
    Log& log_;
};

/// What the fake tuner answers.
// uses-cert: stamp GOLD 8AF5-D96E-DCD1-FD16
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
// uses-cert: stamp GOLD 2BE8-055E-24E8-C5C8
class FakeTuner final : public api::ITunerControl {
public:
    /// Writes into the log, which must outlive the fake.
    // uses-cert: stamp GOLD B2E1-4FFE-BDD6-C18E
    explicit FakeTuner(Log& log) : log_(log) {}

    /// The scripted state.
    // uses-cert: stamp GOLD A81F-2F88-C9A0-F611
    std::expected<api::TunerStatusView, api::PortFailure> status()
        const override
    {
        if (script.absent) {
            return std::unexpected(api::PortFailure::Unavailable);
        }
        return script.now;
    }

    /// Ends the slow tune last asked: the state moves to it.
    // uses-cert: stamp GOLD 9B6D-6429-5A09-983F
    void land() { settle(asked_); }

    /// Logs and, when it works, moves the state to the request.
    // uses-cert: stamp GOLD D174-E785-546F-882A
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
    // uses-cert: stamp GOLD D690-A3D7-5A1A-6830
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
    // uses-cert: stamp GOLD 0FB6-0AE5-0978-78C6
    std::expected<core::Frequency<core::kHz>, api::PortFailure> seek(
        api::SeekDirection, core::Delay<core::ms>) override
    {
        return core::Frequency<core::kHz>{kFmKhz};
    }

    /// No list.
    std::expected<std::vector<api::DabServiceView>, api::PortFailure>
    // uses-cert: stamp GOLD D427-CF7D-F36B-3BD2
    services() const override
    {
        return std::vector<api::DabServiceView>{};
    }

    /// What it answers, open to the test.
    TunerScript script;

private:
    /// Logs the request and keeps it for a landing.
    // uses-cert: stamp GOLD F5A0-4A5A-DA8E-537F
    void note(const api::TuneRequest& request)
    {
        log_.push_back(tuneLine(request));
        asked_ = request;
    }

    /// Why a tune that reached the radio fails, if it does.
    // uses-cert: stamp GOLD 798D-F765-D742-D15F
    std::optional<api::PortFailure> tuneFailed() const
    {
        if (script.slow) {
            return api::PortFailure::Timeout;
        }
        return script.tuneFailure;
    }

    // uses-cert: stamp GOLD 22BE-8034-8EB8-AA0D
    static std::string tuneLine(const api::TuneRequest& request)
    {
        if (request.band == api::TunerBand::Fm) {
            return "tune fm " + std::to_string(request.frequencyKhz);
        }
        return "tune dab " + std::to_string(request.freqIndex);
    }

    // uses-cert: stamp GOLD 18E0-C58F-28E4-5495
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
// uses-cert: stamp GOLD 0D2B-402B-95F8-5EF8
class FakeAudio final : public api::IAudioControl {
public:
    /// The profile last applied.
    // uses-cert: stamp GOLD B47A-47F8-730B-47C5
    std::expected<api::AudioProfileView, api::PortFailure> profile()
        const override
    {
        return now;
    }

    /// Keeps it, unless told to refuse.
    // uses-cert: stamp GOLD ABCC-57E9-98A0-F6F6
    std::expected<void, api::PortFailure> applyEndingOn(
        const api::AudioProfileView& profile,
        api::SourceAfter /*after*/) override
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
// uses-cert: stamp GOLD 7E39-F233-0F7D-9684
class FakeUptime final : public core::IMonotonicClock {
public:
    /// The time set.
    // uses-cert: stamp GOLD D11E-E99A-DD58-24E1
    core::Instant<core::ms> now() const override { return time; }

    /// Now.
    core::Instant<core::ms> time{core::Delay<core::ms>{0}};
};

/// The fake board, which outlives a restart of the services.
// uses-cert: stamp GOLD 8C92-CB10-FD28-371E
struct Board {
    Log log;
    boot_shell_test::FakeEspNvsApi nvs;
    FakeDsp dsp{log};
    FakeTuner tuner{log};
    FakeAudio audio;
    FakeUptime clock;
};

/// The services and the ports of the routes over the board, loaded as at a
/// start.
// uses-cert: stamp GOLD 99C2-53D2-8E80-46BC
struct Radio {
    /// Composes and loads.
    // uses-cert: stamp GOLD 2025-CA5A-7627-DAD9
    explicit Radio(Board& fake)
        : board(fake),
          side({fake.nvs, fake.dsp, fake.dsp, fake.dsp, fake.dsp,
                fake.tuner, sound}),
          ports({fake.tuner, fake.audio, side, fake.clock, mixer})
    {
        static_cast<void>(firmware::loadServices(side));
    }

    /// Runs the services loop for that many rounds.
    // uses-cert: stamp GOLD 650A-CED1-1760-5862
    void run(int rounds)
    {
        for (int round = 0; round < rounds; ++round) {
            side.jobs.list.tick(board.clock.time);
            board.clock.time = board.clock.time + kRound;
        }
    }

    /// Times the line is in the log.
    // uses-cert: stamp GOLD 281B-47EC-28E1-5298
    int count(const std::string& line) const
    {
        int found = 0;
        for (const std::string& each : board.log) {
            found += each == line ? 1 : 0;
        }
        return found;
    }

    Board& board;
    /// What the DSP task would publish.
    dsp::AudioSnapshot sound;
    firmware::ServicesSide side;
    /// The mixer behind the recording port.
    api_test::FakeMixer mixer;
    firmware::ListenerPorts ports;
};

/// The log without the steps of the resume ramp: the volumes above the
/// start-up one, which resume_ramp_tests follows.
// uses-cert: stamp GOLD D725-1F06-C485-BEE7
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
// uses-cert: stamp GOLD 1C44-79AE-85DE-B978
inline std::string playLine()
{
    return "play " + std::to_string(kService);
}

/// The tune of its ensemble.
// uses-cert: stamp GOLD FEB6-A21B-AF77-2604
inline std::string ensembleLine()
{
    return "tune dab " + std::to_string(kEnsemble);
}

/// The listener plays the DAB station at a loud volume, and the state is
/// written.
// uses-cert: stamp GOLD D90F-BFC1-7567-A955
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
// uses-cert: stamp GOLD 4ED9-A81F-0FFE-2C3A
inline void powerAgain(Board& board)
{
    board.dsp.on = false;
    board.tuner.script.now = {};
    board.log.clear();
}

}  // namespace glue_test
