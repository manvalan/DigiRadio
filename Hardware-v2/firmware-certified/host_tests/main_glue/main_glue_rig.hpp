// uses-cert: stamp-file GOLD 145F-532B-D12F-4E73
/// @file
/// The services as main/ composes them, over a fake board: DSP ports, tuner,
/// NVS, delay and clock. Every command is written down in one log.
#pragma once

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
// uses-cert: stamp GOLD D06A-DCA1-0A10-1254
struct TunerScript {
    /// Failure of every tune, when set.
    std::optional<api::PortFailure> tuneFailure;
    /// Failure of every play, when set.
    std::optional<api::PortFailure> playFailure;
    /// Tunes still answered Unavailable.
    int startingCalls{0};
    /// What status() says.
    api::TunerStatusView now{};
};

/// The radio behind the tuner port.
// uses-cert: stamp GOLD 0EF1-3C7D-4E3F-DD87
class FakeTuner final : public api::ITunerControl {
public:
    /// Writes into the log, which must outlive the fake.
    // uses-cert: stamp GOLD 816E-3624-2834-3EAE
    explicit FakeTuner(Log& log) : log_(log) {}

    /// The scripted state.
    // uses-cert: stamp GOLD 4E31-9803-99ED-99A3
    std::expected<api::TunerStatusView, api::PortFailure> status()
        const override
    {
        return script.now;
    }

    /// Logs and, when it works, moves the state to the request.
    // uses-cert: stamp GOLD 7D5F-0524-3CD7-19AB
    std::expected<api::TunerStatusView, api::PortFailure> tune(
        const api::TuneRequest& request) override
    {
        if (script.startingCalls > 0) {
            --script.startingCalls;
            return std::unexpected(api::PortFailure::Unavailable);
        }
        log_.push_back(tuneLine(request));
        if (script.tuneFailure) {
            return std::unexpected(*script.tuneFailure);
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
// uses-cert: stamp GOLD 677E-F33C-F83A-BA29
struct Radio {
    /// Composes and loads.
    // uses-cert: stamp GOLD F258-2E34-D573-A0C7
    explicit Radio(Board& fake)
        : board(fake),
          side({fake.nvs, fake.dsp, fake.dsp, fake.dsp, fake.dsp, fake.tuner,
                fake.delay}),
          ports({fake.tuner, fake.audio, side, fake.clock})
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
    firmware::ListenerPorts ports;
};

}  // namespace glue_test
