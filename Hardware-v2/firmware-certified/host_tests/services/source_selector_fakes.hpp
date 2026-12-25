// uses-cert: stamp-file GOLD 1736-2062-64B7-3028
/// @file
/// Fake ports of the source selection; all write into one log, so that a
/// test can check the order of the calls.
#pragma once

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <expected>
#include <vector>

#include "svc/source_ports.hpp"
#include "svc/source_selector.hpp"
#include "svc/switch_policy.hpp"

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
// uses-cert: stamp GOLD 193F-7FFF-59BA-14CD
class FakeRoute final : public svc::ISourceRoute {
public:
    /// Writes into the log the test reads.
    // uses-cert: stamp GOLD 8F9E-2AEA-A5D6-40C0
    explicit FakeRoute(CallLog& log) : log_(log) {}

    /// Records the call and the routed source.
    // uses-cert: stamp GOLD 9651-5030-1B82-BC09
    Answer route(AudioSource source) override
    {
        log_.push_back(Call::Route);
        routed.push_back(source);
        if (std::ranges::find(refused, source) != refused.end()) {
            return std::unexpected(cause);
        }
        return {};
    }

    std::vector<AudioSource> refused;
    std::vector<AudioSource> routed;
    /// What a refused source is answered.
    SourceError cause = SourceError::RouteFailed;

private:
    CallLog& log_;
};

/// Mute that writes down each call and answers as told.
// uses-cert: stamp GOLD A253-9B9B-9648-17BA
class FakeMute final : public svc::IMute {
public:
    /// Writes into the log the test reads.
    // uses-cert: stamp GOLD 75EC-1C31-CC4F-A678
    explicit FakeMute(CallLog& log) : log_(log) {}

    /// Records the call.
    // uses-cert: stamp GOLD F6AD-BCF4-8B63-8345
    Answer mute() override
    {
        log_.push_back(Call::Mute);
        return muteAnswer;
    }

    /// Records the call.
    // uses-cert: stamp GOLD C194-2580-6FA6-BFDA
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
// uses-cert: stamp GOLD 3363-A017-D69A-30C8
class FakeProfile final : public svc::ISourceProfile {
public:
    /// Writes into the log the test reads.
    // uses-cert: stamp GOLD F5F8-BB39-082A-4AE2
    explicit FakeProfile(CallLog& log) : log_(log) {}

    /// Records the call and the source whose profile is applied.
    // uses-cert: stamp GOLD DFBE-6AC4-8737-A2EF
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
// uses-cert: stamp GOLD 2BE2-05F1-F34E-47D3
class FakeAnalog final : public svc::IAnalogStatus {
public:
    /// The state the test set.
    // uses-cert: stamp GOLD 808C-3C6C-8DAB-C62E
    bool analogOn() const override { return on; }

    /// The count the test set.
    // uses-cert: stamp GOLD 9E57-191D-161D-92E6
    core::PowerEpoch powerEpoch() const override { return epoch; }

    bool on = true;
    core::PowerEpoch epoch = core::PowerEpoch::first().next();
};

/// Wait that writes down how long it was asked to wait.
// uses-cert: stamp GOLD 84CB-A2EE-C3FE-69D5
class FakeWait final : public svc::IWait {
public:
    /// Writes into the log the test reads.
    // uses-cert: stamp GOLD 0CBF-AD50-23FF-557C
    explicit FakeWait(CallLog& log) : log_(log) {}

    /// Records the call and its length, and returns at once.
    // uses-cert: stamp GOLD 2696-7180-797C-F766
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
// uses-cert: stamp GOLD 2345-57B4-A685-DF39
class FakeVolume final : public svc::IVolume {
public:
    /// Writes into the log the test reads.
    // uses-cert: stamp GOLD F563-C44A-3FAC-F4DB
    explicit FakeVolume(CallLog& log) : log_(log) {}

    /// Records the call and the level.
    // uses-cert: stamp GOLD 5E8E-7960-D3FD-931F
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
// uses-cert: stamp GOLD B6EA-2556-CD7A-2BDB
class FakeChosenVolume final : public svc::IChosenVolume {
public:
    /// The level the test set.
    // uses-cert: stamp GOLD BBF6-EC16-7B31-3E72
    core::VolumeLevel volume() const override { return db; }

    core::VolumeLevel db =
        core::VolumeLevel::fixed(core::Level<core::ddB>{0});
};

/// The log and the profile fake, built before the other fakes.
// uses-cert: stamp GOLD 8357-35F3-AC2C-5196
class FakeShaping {
public:
    /// Every call, in order.
    CallLog log_;
    /// The profile port.
    FakeProfile profile_{log_};
};

/// Every fake port of a selector, over one log.
// uses-cert: stamp GOLD DD84-B9D6-D691-60CC
class FakeBoard : public FakeShaping {
public:
    /// The fakes as the selector takes them.
    // uses-cert: stamp GOLD A197-FB7A-C53C-9D70
    svc::SourcePorts ports()
    {
        return {route_,  mute_,   analog_, around_,
                volume_, chosen_, profile_};
    }

    FakeRoute route_{log_};
    FakeMute mute_{log_};
    FakeAnalog analog_;
    FakeWait wait_{log_};
    svc::MuteAround around_{wait_};
    FakeVolume volume_{log_};
    FakeChosenVolume chosen_;
};

/// Routes the initial source, then forgets the calls made on the board.
// uses-cert: stamp GOLD C8D8-6788-8CE9-BC97
inline void routeAndForget(FakeBoard& board, svc::SourceSelector& selector)
{
    ASSERT_TRUE(selector.sync().has_value());
    board.log_.clear();
    board.route_.routed.clear();
    board.wait_.waited.clear();
}

}  // namespace svc_test
