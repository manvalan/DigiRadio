// uses-cert: stamp-file GOLD 144B-1E54-A02C-AA4E
/// @file
/// Fake of the start of listening, and the ports the routes take over it.
#pragma once

#include <cstddef>
#include <expected>
#include <optional>

#include "api/listen_answers.hpp"
#include "api/listen_start.hpp"
#include "endpoint_test_support.hpp"
#include "fake_analog_ports.hpp"

namespace api_test {

/// What the start of listening was asked.
// uses-cert: stamp GOLD 9F68-D1B8-CD9B-EF1D
struct ListenCalls {
    /// Calls of start().
    std::size_t starts = 0;
    /// Calls of listened().
    std::size_t listens = 0;
    /// Target of the last start().
    std::optional<svc::TuneTarget> target;
    /// Channel of the last call.
    std::optional<commands::Channel> channel;
};

/// A start that answers AlreadyOn, or what the test set.
// uses-cert: stamp GOLD 761B-FEB3-3DDD-8FED
class FakeListenStart final : public api::IListenStart {
public:
    /// The answer of start().
    std::expected<api::ListenStart, platform::PlatformError> answer{
        api::ListenStart::AlreadyOn};
    /// What it was asked.
    ListenCalls calls;

    /// Records the call and answers the set answer.
    [[nodiscard]] std::expected<api::ListenStart, platform::PlatformError>
    // uses-cert: stamp GOLD 4776-9C84-55D1-7472
    start(const std::optional<svc::TuneTarget>& target,
          commands::Channel channel, core::Instant<core::ms>) override
    {
        ++calls.starts;
        calls.target = target;
        calls.channel = channel;
        return answer;
    }

    /// Records the call.
    // uses-cert: stamp GOLD 2438-5207-93DF-035E
    void listened(commands::Channel channel) override
    {
        ++calls.listens;
        calls.channel = channel;
    }
};

/// A fake start, its clock, its gate and the ports of the routes over them.
// uses-cert: stamp GOLD 1CD7-701A-B10E-08E3
struct ListenWorld {
    /// The start of listening.
    FakeListenStart start;
    /// The time of the commands.
    FakeClock clock;
    /// The gate asked for AnalogOn.
    FakeCommandGate gate;
    /// What the routes take.
    api::ListenPorts ports{start, clock, gate};
};

}  // namespace api_test
