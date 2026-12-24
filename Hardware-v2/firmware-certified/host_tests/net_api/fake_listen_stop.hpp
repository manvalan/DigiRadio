// uses-cert: stamp-file GOLD 93E0-2E20-FF65-48F6
/// @file
/// A fake of the stop of a person, for the tests of the stop routes.
#pragma once

#include <expected>
#include <vector>

#include "api/listen_stop.hpp"

namespace api_test {

/// One stop asked of the fake stopper.
// uses-cert: stamp GOLD 30F5-7F30-5CFF-762A
struct StopCall {
    /// The channel it came from.
    commands::Channel channel;
    /// When it was asked.
    core::Instant<core::ms> at;
};

/// A stopper that answers what the test sets and records the calls.
// uses-cert: stamp GOLD E2B3-F595-D1CD-B5FD
class FakeListenStop final : public api::IListenStop {
public:
    /// The chosen answer, noting the channel and the time.
    // uses-cert: stamp GOLD CF7A-3F03-8F6F-1D37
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
    // uses-cert: stamp GOLD C6F0-FFB0-9810-607E
    scripted() const
    {
        return answer;
    }
};

}  // namespace api_test
