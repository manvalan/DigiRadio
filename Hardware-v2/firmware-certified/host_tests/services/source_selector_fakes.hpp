// uses-cert: stamp-file GOLD 2E86-7B18-F47F-BFD3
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
enum class Call { Mute, Wait, Route, Unmute };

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
// uses-cert: stamp GOLD F26F-DD8A-7C31-A312
class FakeAnalog final : public svc::IAnalogStatus {
public:
    /// The state the test set.
    // uses-cert: stamp GOLD 623B-C81B-C269-3423
    bool analogOn() const override { return on; }

    /// The count the test set.
    // uses-cert: stamp GOLD 9441-8929-8C5A-BFB5
    std::uint32_t powerCycles() const override { return cycles; }

    bool on = true;
    std::uint32_t cycles = 1;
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

}  // namespace svc_test
