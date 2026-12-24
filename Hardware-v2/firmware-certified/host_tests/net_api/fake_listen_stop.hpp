// uses-cert: stamp-file GOLD FEE7-F611-D04D-BCAA
/// @file
/// A fake of the stop of a person, for the tests of the stop routes.
#pragma once

#include <expected>
#include <vector>

#include "api/listen_stop.hpp"

namespace api_test {

/// One stop asked of the fake stopper.
// uses-cert: stamp GOLD 547E-9077-C14E-DB19
struct StopCall {
    /// The channel it came from.
    commands::Channel channel;
    /// When it was asked.
    core::Instant<core::ms> at;
};

/// A stopper that answers what the test sets and records the calls.
// uses-cert: stamp GOLD FD02-2619-631D-4944
class FakeListenStop final : public api::IListenStop {
public:
    /// The chosen answer, noting the channel and the time.
    // uses-cert: stamp GOLD 554C-F366-32D7-B5B5
    std::expected<api::ListenStopped, platform::PlatformError> stop(
        commands::Channel channel, core::Instant<core::ms> now) override
    {
        calls.push_back(StopCall{channel, now});
        return scripted();
    }

    /// Answer given to every stop.
    std::expected<api::ListenStopped, platform::PlatformError> answer =
        api::ListenStopped::Stopping;
    /// The stops asked so far, in order.
    std::vector<StopCall> calls;

private:
    /// The scripted outcome.
    [[nodiscard]] std::expected<api::ListenStopped, platform::PlatformError>
    // uses-cert: stamp GOLD EC11-25CD-2370-6176
    scripted() const
    {
        return answer;
    }
};

}  // namespace api_test
