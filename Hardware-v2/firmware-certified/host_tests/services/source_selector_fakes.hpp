// uses-cert: stamp-file GOLD A9AB-A7E0-C44D-2F4F
/// @file
/// Fake ports of the source selection; all write into one log, so that a
/// test can check the order of the calls.
#pragma once

#include <algorithm>
#include <cstdint>
#include <expected>
#include <vector>

#include "svc/source_ports.hpp"

namespace svc_test {

using svc::AudioSource;
using svc::SourceError;

/// One call a fake port received.
enum class Call { Mute, Wait, Volume, Route, Profile, Unmute };

/// Every call the selector made, in order.
using CallLog = std::vector<Call>;

/// What a fake port answers.
using Answer = std::expected<void, SourceError>;

/// Route that writes down each call and refuses the sources it is told to.
// uses-cert: stamp GOLD 841B-4DC4-9558-10F5
class FakeRoute final : public svc::ISourceRoute {
public:
    /// Writes into the log the test reads.
    // uses-cert: stamp GOLD 026A-30F0-B31C-4E3A
    explicit FakeRoute(CallLog& log) : log_(log) {}

    /// Records the call and the routed source.
    // uses-cert: stamp GOLD 6907-6E47-AD56-6B95
    Answer route(AudioSource source) override
    {
        log_.push_back(Call::Route);
        routed.push_back(source);
        if (std::ranges::find(refused, source) != refused.end()) {
            return std::unexpected(SourceError::RouteFailed);
        }
        return {};
    }

    std::vector<AudioSource> refused;
    std::vector<AudioSource> routed;

private:
    CallLog& log_;
};

/// Mute that writes down each call and answers as told.
// uses-cert: stamp GOLD DDE1-DD4D-409B-8F54
class FakeMute final : public svc::IMute {
public:
    /// Writes into the log the test reads.
    // uses-cert: stamp GOLD 96C0-0B12-FC40-1D1E
    explicit FakeMute(CallLog& log) : log_(log) {}

    /// Records the call.
    // uses-cert: stamp GOLD 0B2B-69A5-D5BB-5513
    Answer mute() override
    {
        log_.push_back(Call::Mute);
        return muteAnswer;
    }

    /// Records the call.
    // uses-cert: stamp GOLD F8C8-7BE5-9EB3-DBD1
    Answer unmute() override
    {
        log_.push_back(Call::Unmute);
        return unmuteAnswer;
    }

    Answer muteAnswer{};
    Answer unmuteAnswer{};

private:
    CallLog& log_;
};

/// Profile port that writes down each call and answers as told.
// uses-cert: stamp GOLD 760F-0F21-BCF3-FCB7
class FakeProfile final : public svc::ISourceProfile {
public:
    /// Writes into the log the test reads.
    // uses-cert: stamp GOLD F2B7-4AEA-AF48-1BCA
    explicit FakeProfile(CallLog& log) : log_(log) {}

    /// Records the call and the source whose profile is applied.
    // uses-cert: stamp GOLD 2C47-FC80-DB36-FAC8
    Answer apply(AudioSource source) override
    {
        log_.push_back(Call::Profile);
        applied.push_back(source);
        return answer;
    }

    /// What the next calls answer.
    Answer answer{};
    /// The sources asked for, in order.
    std::vector<AudioSource> applied;

private:
    CallLog& log_;
};

/// Analog supply in the state the test sets.
// uses-cert: stamp GOLD F3C4-2626-6400-2AB4
class FakeAnalog final : public svc::IAnalogStatus {
public:
    /// The state the test set.
    // uses-cert: stamp GOLD 623B-C81B-C269-3423
    bool analogOn() const override { return on; }

    /// The count the test set.
    // uses-cert: stamp GOLD 8006-EB23-4892-59C9
    core::PowerEpoch powerEpoch() const override { return epoch; }

    bool on = true;
    core::PowerEpoch epoch = core::PowerEpoch::first().next();
};

/// Wait that writes down how long it was asked to wait.
// uses-cert: stamp GOLD 653B-8B1E-FF33-484E
class FakeWait final : public svc::IWait {
public:
    /// Writes into the log the test reads.
    // uses-cert: stamp GOLD 7CC9-B49F-6587-EC25
    explicit FakeWait(CallLog& log) : log_(log) {}

    /// Records the call and its length, and returns at once.
    // uses-cert: stamp GOLD 6E98-D555-706C-4DAE
    void wait(core::Delay<core::ms> time) override
    {
        log_.push_back(Call::Wait);
        waited.push_back(time);
    }

    std::vector<core::Delay<core::ms>> waited;

private:
    CallLog& log_;
};

/// Volume that writes down what it is set to and answers as told.
// uses-cert: stamp GOLD 3C56-E137-1AED-F3FC
class FakeVolume final : public svc::IVolume {
public:
    /// Writes into the log the test reads.
    // uses-cert: stamp GOLD 6BDE-87C8-B9D1-C07C
    explicit FakeVolume(CallLog& log) : log_(log) {}

    /// Records the call and the level.
    // uses-cert: stamp GOLD 1636-DE3F-E88F-549F
    std::expected<void, svc::VolumeError> setVolume(
        core::VolumeLevel level) override
    {
        log_.push_back(Call::Volume);
        levelsDb.push_back(level);
        return answer;
    }

    std::expected<void, svc::VolumeError> answer{};
    std::vector<core::VolumeLevel> levelsDb;

private:
    CallLog& log_;
};

/// The volume the listener chose, as the test sets it.
// uses-cert: stamp GOLD 0019-F445-13B0-7C99
class FakeChosenVolume final : public svc::IChosenVolume {
public:
    /// The level the test set.
    // uses-cert: stamp GOLD C2D6-A8DF-7C84-2CA1
    core::VolumeLevel volume() const override { return db; }

    core::VolumeLevel db =
        core::VolumeLevel::fixed(core::Level<core::ddB>{0});
};

/// The log and the profile fake, built before the other fakes.
// uses-cert: stamp GOLD C3F3-F7BA-8F72-E169
class FakeShaping {
public:
    /// Every call, in order.
    CallLog log_;
    /// The profile port.
    FakeProfile profile_{log_};
};

/// Every fake port of a selector, over one log.
// uses-cert: stamp GOLD A069-C6D5-9B90-EB98
class FakeBoard : public FakeShaping {
public:
    /// The fakes as the selector takes them.
    // uses-cert: stamp GOLD DD12-E131-66FD-F096
    svc::SourcePorts ports()
    {
        return {route_, mute_,   analog_, wait_,
                volume_, chosen_, profile_};
    }

    FakeRoute route_{log_};
    FakeMute mute_{log_};
    FakeAnalog analog_;
    FakeWait wait_{log_};
    FakeVolume volume_{log_};
    FakeChosenVolume chosen_;
};

}  // namespace svc_test
