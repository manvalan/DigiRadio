// uses-cert: stamp-file GOLD C5EF-A29A-94BB-7AD4
/// @file
/// Doubles of the SNTP client and of the monotonic clock.
#pragma once

#include <expected>
#include <string>

#include "clock_shell_test_constants.hpp"
#include "core/monotonic_clock.hpp"
#include "svc_shell/sntp_api.hpp"

namespace svc_shell_test {

/// Counts the starts, answers what the test chose and keeps the listener.
// uses-cert: stamp GOLD A166-8A20-F1F1-DCA4
class FakeSntpApi final : public svc_shell::ISntpApi {
public:
    /// Makes the next starts fail.
    // uses-cert: stamp GOLD 73C8-4281-11E8-BCC1
    void refuse() { result_ = std::unexpected(Error::StartFailed); }

    /// Makes the next starts succeed.
    // uses-cert: stamp GOLD 42FF-9425-E811-F386
    void accept() { result_ = {}; }

    // uses-cert: stamp GOLD 71E4-EED8-1AD0-84B0
    std::expected<void, svc_shell::SntpError> start(
        const svc_shell::SntpSettings& settings,
        svc_shell::ISntpListener& listener) override
    {
        ++starts_;
        server_ = settings.server;
        listener_ = &listener;
        return result_;
    }

    /// How many times the client was started.
    // uses-cert: stamp GOLD 6E26-EC44-AA35-9F1A
    [[nodiscard]] int starts() const { return starts_; }

    /// The server of the last start.
    // uses-cert: stamp GOLD EDAF-B01B-8072-9F9B
    [[nodiscard]] const std::string& server() const { return server_; }

    /// The listener of the last start, or null.
    // uses-cert: stamp GOLD 8400-98E8-7477-0CD2
    [[nodiscard]] svc_shell::ISntpListener* listener() const
    {
        return listener_;
    }

private:
    using Error = svc_shell::SntpError;
    std::expected<void, Error> result_;
    int starts_{0};
    std::string server_;
    svc_shell::ISntpListener* listener_{nullptr};
};

/// A monotonic clock that always shows the instant of the tests.
// uses-cert: stamp GOLD 89AF-6A3D-D78D-ADF0
class StillClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD 7686-2C92-E237-86C3
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return core::Instant<core::ms>{core::Delay<core::ms>{kReadAtMs}};
    }
};

}  // namespace svc_shell_test
