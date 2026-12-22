// uses-cert: stamp-file GOLD 6531-E34C-45CF-F55A
/// @file
/// A radio made of fakes of every port of the audio test. The meters read
/// what the fake sources really play, so a test checks the order of the
/// steps and not only the calls.
#pragma once

#include <functional>
#include <optional>
#include <vector>

#include "atest/ports.hpp"
#include "atest/report.hpp"
#include "audio_test_values.hpp"

namespace atest::fakes {

/// Time that only passes when waited.
// uses-cert: stamp GOLD B5FD-F14B-B6E8-32D8
class FakeClock final : public core::IMonotonicClock, public svc::IWait {
public:
    /// Milliseconds since the start.
    core::Delay<core::ms> passed{0};

    /// The time waited so far.
    // uses-cert: stamp GOLD D4E4-BEE1-A6B3-4CE6
    core::Instant<core::ms> now() const override
    {
        return core::Instant<core::ms>{passed};
    }

    /// Lets the time pass at once.
    // uses-cert: stamp GOLD 7696-4319-CEA9-4966
    void wait(core::Delay<core::ms> time) override { passed = passed + time; }
};

/// What was asked of the ESP32 side.
// uses-cert: stamp GOLD 10DD-1097-576C-1BDC
struct I2sUse {
    bool played = false;
    int listens = 0;
    int plays = 0;
};

/// What the outputs and the sources are doing, as a test reads it back.
// uses-cert: stamp GOLD 370F-C7EE-3235-513F
struct Sound {
    core::VolumeLevel volume = kUserVolume;
    dsp::MuteState output = dsp::MuteState::Passing;
    dsp::TestSignal signal = dsp::TestSignal::Programme;
    bool tunerTone = false;
    bool tunerMuted = false;
    I2sUse i2s{};
};

/// The tuner tone.
// uses-cert: stamp GOLD 685A-D405-E01D-75B0
class FakeRadio final : public radio_api::IRadioTestSource {
public:
    /// Plays into the sound.
    // uses-cert: stamp GOLD FF5D-27F8-4D6D-7744
    explicit FakeRadio(Sound& sound) : sound_(sound) {}

    /// Set to make start or mute fail.
    bool broken = false;
    /// Calls of stop.
    int stops = 0;

    /// Starts the tone, unless broken.
    // uses-cert: stamp GOLD 8242-F961-8169-A90C
    std::expected<void, radio_api::ToneSourceError> start(
        radio_api::ToneFrequency, radio_api::ToneAmplitude) override
    {
        sound_.tunerTone = !broken;
        sound_.tunerMuted = false;
        return answer();
    }

    /// Silences the tone.
    // uses-cert: stamp GOLD D9B0-4BAD-C7D1-73E2
    std::expected<void, radio_api::ToneSourceError> mute(
        radio_api::ToneMute state) override
    {
        sound_.tunerMuted = state == radio_api::ToneMute::Muted;
        return answer();
    }

    /// Ends the tone.
    // uses-cert: stamp GOLD BA2E-4477-6188-155C
    void stop() override
    {
        ++stops;
        sound_.tunerTone = false;
    }

private:
    // uses-cert: stamp GOLD C006-A3C4-1087-FDE0
    std::expected<void, radio_api::ToneSourceError> answer() const
    {
        if (broken) {
            return std::unexpected(radio_api::ToneSourceError::Failed);
        }
        return {};
    }

    Sound& sound_;
};

/// What a test makes the DSP do.
// uses-cert: stamp GOLD D8E0-50CD-F231-1E29
struct ProbeScript {
    /// Set to refuse the restore point.
    std::optional<dsp::DspBlocked> blocked;
    /// Set to fail every measure.
    std::optional<dsp::ProbeError> measureError;
    /// What the transmitter registers hold.
    dsp::SpdifState spdif = dsp::SpdifState::AsProgrammed;
    /// Set to fail every command that changes the sound.
    std::optional<dsp::ProbeError> commandError;
    /// Level of a meter whose source plays.
    core::Level<core::ddBFS> loud = kLoud;
    /// Level of a meter whose source is silent.
    core::Level<core::ddBFS> quiet = kQuiet;
    /// Run at each arm, to change the world in mid test.
    std::function<void()> onArm = [] {};
};

/// A TEST_SELECT that does not go back to pink noise, which only the
/// restore of a test ever asks, and what the reload does about it.
// uses-cert: stamp GOLD 8A22-778F-B8A6-7B9E
struct SignalFault {
    /// Restores still to be refused.
    std::size_t refusals = 0;
    /// Set to have the reload refused.
    bool reloadRefused = false;
    /// Looks at the program before it is ready.
    mutable std::size_t loadingLooks = 0;
    /// Reloads asked.
    int reloads = 0;
    /// The speaker when the reload was asked.
    std::optional<dsp::MuteState> speakerAtReload{};
};

/// The DSP: its meters follow the sound.
// uses-cert: stamp GOLD 9BAE-0A35-690E-2FD7
class FakeLineProbe final : public dsp::IDspLineProbe {
public:
    /// Listens to the sound.
    // uses-cert: stamp GOLD EFA7-A35C-6D48-A947
    explicit FakeLineProbe(Sound& sound) : sound_(sound) {}

    /// What the test makes go wrong or change.
    ProbeScript script;
    /// The stuck signal, none unless a test sets it.
    SignalFault fault;
    /// Measures armed, in order.
    std::vector<dsp::ProbeRequest> asked;

    /// What the sound is now, unless told to refuse.
    std::expected<dsp::DspRestorePoint, dsp::DspBlocked>
    // uses-cert: stamp GOLD 2772-DAAC-9D6B-BDAB
    restorePoint() const override
    {
        if (script.blocked) {
            return std::unexpected(*script.blocked);
        }
        return dsp::DspRestorePoint{
            sound_.volume, sound_.output, sound_.signal};
    }

    /// Ready once the looks of a reload are spent.
    // uses-cert: stamp GOLD C2D4-9592-D7F7-6E9C
    std::expected<void, dsp::DspBlocked> programReady() const override
    {
        if (fault.loadingLooks > 0) {
            --fault.loadingLooks;
            return std::unexpected(dsp::DspBlocked::Loading);
        }
        return {};
    }

    /// Records the measure.
    // uses-cert: stamp GOLD E273-8AAE-32E7-4FF5
    std::expected<dsp::ProbeSlot::Ticket, dsp::ProbeError> arm(
        const dsp::ProbeRequest& request) override
    {
        asked.push_back(request);
        script.onArm();
        return dsp::ProbeSlot::Ticket{};
    }

    /// The level the last armed meter hears now.
    // uses-cert: stamp GOLD 6D31-A352-2D2C-CD02
    std::expected<dsp::StereoLevel, dsp::ProbeError> collect(
        dsp::ProbeSlot::Ticket, core::Delay<core::ms>) override
    {
        if (script.measureError) {
            return std::unexpected(*script.measureError);
        }
        const auto level =
            heard(asked.back().meter.left) ? script.loud : script.quiet;
        return dsp::StereoLevel{level, level};
    }

    /// The registers, unless measures are failing.
    // uses-cert: stamp GOLD 9634-0589-E9A6-64DE
    std::expected<dsp::SpdifState, dsp::ProbeError> checkSpdif(
        core::Delay<core::ms>) override
    {
        if (script.measureError) {
            return std::unexpected(*script.measureError);
        }
        return script.spdif;
    }

    /// Changes what plays.
    // uses-cert: stamp GOLD 1EB8-F048-8CE7-2C54
    std::expected<void, dsp::ProbeError> setTestSignal(
        dsp::TestSignal signal) override
    {
        if (signal == dsp::TestSignal::Pink && fault.refusals > 0) {
            --fault.refusals;
            return std::unexpected(dsp::ProbeError::Dsp);
        }
        return change([this, signal] { sound_.signal = signal; });
    }

    /// Mutes the speaker.
    // uses-cert: stamp GOLD 087C-3D76-7BA2-1191
    std::expected<void, dsp::ProbeError> setOutputMute(
        dsp::MuteState state) override
    {
        return change([this, state] { sound_.output = state; });
    }

    /// A download: everything as the program ships it, and silent.
    // uses-cert: stamp GOLD A36D-687E-72F9-44F5
    std::expected<void, dsp::ProbeError> reloadProgram() override
    {
        ++fault.reloads;
        fault.speakerAtReload = sound_.output;
        if (fault.reloadRefused) {
            return std::unexpected(dsp::ProbeError::Dsp);
        }
        return change([this] {
            fault.refusals = 0;
            sound_.signal = dsp::TestSignal::Programme;
            sound_.output = dsp::MuteState::Passing;
            sound_.volume = kSilentVolume;
        });
    }

private:
    // uses-cert: stamp GOLD 745B-45FC-1260-A56A
    bool heard(dsp::MeterId meter) const
    {
        const bool tone = sound_.signal == dsp::TestSignal::Tone;
        switch (meter) {
        case dsp::MeterId::RadioLeft:
            return sound_.tunerTone && !sound_.tunerMuted;
        case dsp::MeterId::OutBluetoothLeft:
            return tone && sound_.output == dsp::MuteState::Passing;
        case dsp::MeterId::Esp32Left:
            return sound_.i2s.played;
        default:
            return false;
        }
    }

    template <typename Change>
    // uses-cert: stamp GOLD DFA0-F76D-20F9-0A03
    std::expected<void, dsp::ProbeError> change(Change apply)
    {
        if (script.commandError) {
            return std::unexpected(*script.commandError);
        }
        apply();
        return {};
    }

    Sound& sound_;
};

/// The volume command.
// uses-cert: stamp GOLD 5A31-6FB4-9EC0-1E00
class FakeVolume final : public svc::IVolume {
public:
    /// Sets the volume of the sound.
    // uses-cert: stamp GOLD C115-9F67-6E8B-C7A8
    explicit FakeVolume(Sound& sound) : sound_(sound) {}

    /// Set to refuse every change.
    bool broken = false;

    /// Keeps the volume, unless broken.
    // uses-cert: stamp GOLD 21C1-C221-63A8-BA5B
    std::expected<void, svc::VolumeError> setVolume(
        core::VolumeLevel volume) override
    {
        if (broken) {
            return std::unexpected(svc::VolumeError::Failed);
        }
        sound_.volume = volume;
        return {};
    }

private:
    Sound& sound_;
};

/// The module: answers what it is told, from a given time on.
// uses-cert: stamp GOLD 5EA7-7722-2413-7745
class FakeA2dp final : public bt1058::IA2dpProbe {
public:
    /// Reads the time of the board.
    // uses-cert: stamp GOLD DF33-C211-ECEA-092A
    explicit FakeA2dp(const FakeClock& clock) : clock_(clock) {}

    /// What the module says.
    std::optional<bt1058::A2dpOutcome> outcome = bt1058::A2dpPass{};
    /// No answer before this time.
    core::Delay<core::ms> answersFrom{0};
    /// Readings asked.
    int refreshes = 0;

    /// Counts the request.
    // uses-cert: stamp GOLD 6DA3-1C51-9251-5F08
    void refresh() noexcept override { ++refreshes; }

    /// The outcome, once its time has come.
    // uses-cert: stamp GOLD DAEA-912E-5352-0799
    std::optional<bt1058::A2dpOutcome> check(
        core::Instant<core::ms>) const override
    {
        if (clock_.passed < answersFrom) {
            return std::nullopt;
        }
        return outcome;
    }

private:
    const FakeClock& clock_;
};

/// The ESP32 side.
// uses-cert: stamp GOLD D1A4-CFEB-D961-5D36
class FakeI2s final : public aio::II2sProbe {
public:
    /// Plays into the sound.
    // uses-cert: stamp GOLD C67E-24B4-26D6-770A
    explicit FakeI2s(Sound& sound) : sound_(sound) {}

    aio::ListenReport heard{aio::ProbePass{}, std::nullopt};
    aio::PlayOutcome sent = aio::Played{aio::FrameCount{1}};

    /// What the listen is told to say.
    // uses-cert: stamp GOLD 07CA-6780-B0DE-1CBB
    aio::ListenReport listen(const aio::ToneExpectation&) override
    {
        ++sound_.i2s.listens;
        return heard;
    }

    /// Sends the tone, when told that it can.
    // uses-cert: stamp GOLD 0759-E304-39A2-0368
    aio::PlayOutcome play(const aio::ProbeTone&, aio::ProbeDuration) override
    {
        ++sound_.i2s.plays;
        sound_.i2s.played = std::holds_alternative<aio::Played>(sent);
        return sent;
    }

private:
    Sound& sound_;
};

/// Every condition of the admission, settable.
// uses-cert: stamp GOLD E9DC-D667-E302-AFFA
class FakeConditions final : public svc::IAnalogStatus,
                             public dsp::IUpdateActivity,
                             public IRestartWatch,
                             public IFadeActivity,
                             public dsp::IBridgeActivity,
                             public dsp::IEspI2sOption {
public:
    bool analog = true;
    core::PowerEpoch epoch = core::PowerEpoch::first();
    bool updating = false;
    bool restarting = false;
    bool ramping = false;
    dsp::BridgeState bridge = dsp::BridgeState::Closed;
    bool i2sOn = true;

    /// The supply.
    // uses-cert: stamp GOLD 4979-B7F9-1689-6E18
    bool analogOn() const override { return analog; }
    /// Its power-up.
    // uses-cert: stamp GOLD CC66-BD9E-B5DF-B618
    core::PowerEpoch powerEpoch() const override { return epoch; }
    /// An update.
    // uses-cert: stamp GOLD A65C-08F3-25EE-9F00
    bool inProgress() const override { return updating; }
    /// A restart.
    // uses-cert: stamp GOLD 3F29-AA7A-C2CB-740E
    bool restartScheduled() const override { return restarting; }
    /// A fade.
    // uses-cert: stamp GOLD A216-D39E-D10B-A866
    bool fading() const override { return ramping; }
    /// The bridge.
    // uses-cert: stamp GOLD C188-9822-5806-38B1
    dsp::BridgeState state() const override { return bridge; }
    /// The I2S option.
    // uses-cert: stamp GOLD 4279-9903-578B-43BE
    bool enabled() const override { return i2sOn; }
};

/// The fakes of the sources.
// uses-cert: stamp GOLD 9C66-9B09-5524-FC99
struct FakeSources {
    /// Board time and sound the fakes share.
    // uses-cert: stamp GOLD B25D-B9AD-A548-E490
    FakeSources(Sound& sound, const FakeClock& clock)
        : radio(sound), a2dp(clock), i2s(sound) {}

    /// Tuner.
    FakeRadio radio;
    /// Module.
    FakeA2dp a2dp;
    /// ESP32 I2S.
    FakeI2s i2s;
};

/// The whole board.
// uses-cert: stamp GOLD C6BC-27A1-6B17-4053
struct Board {
    /// What is heard.
    Sound sound;
    /// Time.
    FakeClock clock;
    /// DSP.
    FakeLineProbe dsp{sound};
    /// Volume command.
    FakeVolume volume{sound};
    /// Test sources.
    FakeSources sources{sound, clock};
    /// Admission.
    FakeConditions conditions;
    /// The ports over all of it.
    AudioTestPorts ports{{dsp, volume, clock, clock},
        {sources.radio, sources.a2dp, sources.i2s, conditions},
        {conditions, conditions, conditions, conditions, conditions}};
};

}  // namespace atest::fakes
