// uses-cert: stamp-file GOLD 7A5D-B076-5EF2-88A1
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
// uses-cert: stamp GOLD 4C87-716A-14C1-0B34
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
// uses-cert: stamp GOLD ACEB-B54C-EF01-6C78
class FakeListenStart final : public api::IListenStart {
public:
    /// The answer of start().
    std::expected<api::ListenStart, platform::PlatformError> answer{
        api::ListenStart::AlreadyOn};
    /// What it was asked.
    ListenCalls calls;

    /// Records the call and answers the set answer.
    [[nodiscard]] std::expected<api::ListenStart, platform::PlatformError>
    // uses-cert: stamp GOLD 56A1-EDBC-5846-AFAE
    start(const std::optional<svc::TuneTarget>& target,
          commands::Channel channel, core::Instant<core::ms>) override
    {
        ++calls.starts;
        calls.target = target;
        calls.channel = channel;
        return answer;
    }

    /// Records the call.
    // uses-cert: stamp GOLD 4303-6DDA-CEE5-34C6
    void listened(commands::Channel channel) override
    {
        ++calls.listens;
        calls.channel = channel;
    }
};

/// A fake start, its clock, its gate and the ports of the routes over them.
// uses-cert: stamp GOLD C318-70E9-5802-0EAD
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
