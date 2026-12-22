// uses-cert: stamp-file GOLD 639B-DCCE-FE92-ABF0
/// @file
/// Fake ports of the source selection; all write into one log, so that a
/// test can check the order of the calls.
#pragma once

#include <algorithm>
#include <cstdint>
#include <expected>
#include <vector>

#include "core/power_epoch.hpp"
#include "svc/source_ports.hpp"

namespace svc_test {

using svc::AudioSource;
using svc::SourceError;

/// One call a fake port received.
enum class Call { Mute, Wait, Volume, Route, Unmute };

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

/// Analog supply in the state the test sets.
// uses-cert: stamp GOLD CEC9-0D69-F5BF-690D
class FakeAnalog final : public svc::IAnalogStatus {
public:
    /// The state the test set.
    // uses-cert: stamp GOLD 623B-C81B-C269-3423
    bool analogOn() const override { return on; }

    /// The count the test set.
    // uses-cert: stamp GOLD 2058-088D-9F4A-9F84
    core::PowerEpoch powerCycles() const override { return cycles; }

    bool on = true;
    core::PowerEpoch cycles = core::PowerEpoch::first().next();
};

/// Wait that writes down how long it was asked to wait.
// uses-cert: stamp GOLD A7DB-BE4A-918C-1E54
class FakeWait final : public svc::IWait {
public:
    /// Writes into the log the test reads.
    // uses-cert: stamp GOLD 7CC9-B49F-6587-EC25
    explicit FakeWait(CallLog& log) : log_(log) {}

    /// Records the call and its length, and returns at once.
    // uses-cert: stamp GOLD E88D-6920-D67E-9194
    void wait(std::uint32_t ms) override
    {
        log_.push_back(Call::Wait);
        waitedMs.push_back(ms);
    }

    std::vector<std::uint32_t> waitedMs;

private:
    CallLog& log_;
};

/// Volume that writes down what it is set to and answers as told.
// uses-cert: stamp GOLD 7FD4-8811-8FD1-433A
class FakeVolume final : public svc::IVolume {
public:
    /// Writes into the log the test reads.
    // uses-cert: stamp GOLD 6BDE-87C8-B9D1-C07C
    explicit FakeVolume(CallLog& log) : log_(log) {}

    /// Records the call and the level.
    // uses-cert: stamp GOLD 8A1B-1400-2D75-1A44
    std::expected<void, svc::VolumeError> setVolume(int db) override
    {
        log_.push_back(Call::Volume);
        levelsDb.push_back(db);
        return answer;
    }

    std::expected<void, svc::VolumeError> answer{};
    std::vector<int> levelsDb;

private:
    CallLog& log_;
};

/// The volume the listener chose, as the test sets it.
// uses-cert: stamp GOLD 9459-00DC-9ABD-6116
class FakeChosenVolume final : public svc::IChosenVolume {
public:
    /// The level the test set.
    // uses-cert: stamp GOLD 8EFD-7395-48F0-3B96
    int volumeDb() const override { return db; }

    int db = 0;
};

/// Every fake port of a selector, over one log.
// uses-cert: stamp GOLD D2E5-22F9-663E-4651
class FakeBoard {
public:
    /// The fakes as the selector takes them.
    // uses-cert: stamp GOLD A7B9-2122-58BC-1D93
    svc::SourcePorts ports()
    {
        return {route_, mute_, analog_, wait_, volume_, chosen_};
    }

    CallLog log_;
    FakeRoute route_{log_};
    FakeMute mute_{log_};
    FakeAnalog analog_;
    FakeWait wait_{log_};
    FakeVolume volume_{log_};
    FakeChosenVolume chosen_;
};

}  // namespace svc_test
