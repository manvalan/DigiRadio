// uses-cert: stamp-file GOLD 90C9-79AB-5FFB-97FC
/// @file
/// Doubles of the SNTP client and of the monotonic clock.
#pragma once

#include <expected>
#include <optional>

#include "clock_shell_test_constants.hpp"
#include "core/monotonic_clock.hpp"
#include "svc_shell/sntp_api.hpp"

namespace svc_shell_test {

/// Counts the starts, answers what the test chose and keeps the listener.
// uses-cert: stamp GOLD 225D-C0B0-C539-4FA1
class FakeSntpApi final : public svc_shell::ISntpApi {
public:
    /// Makes the next starts fail.
    // uses-cert: stamp GOLD 3738-94C3-8898-E31A
    void refuse() { result_ = std::unexpected(Error::StartFailed); }

    /// Makes the next starts succeed.
    // uses-cert: stamp GOLD 6A4A-D251-9FB0-0E9E
    void accept() { result_ = {}; }

    // uses-cert: stamp GOLD FD02-5CE8-5304-31FA
    std::expected<void, svc_shell::SntpError> start(
        const svc_shell::SntpSettings& settings,
        svc_shell::ISntpListener& listener) override
    {
        ++starts_;
        settings_ = settings;
        listener_ = &listener;
        return result_;
    }

    /// How many times the client was started.
    // uses-cert: stamp GOLD 14BA-2CB0-0413-BD98
    [[nodiscard]] int starts() const { return starts_; }

    /// The settings of the last start.
    // uses-cert: stamp GOLD E919-60C4-F58D-08A1
    [[nodiscard]] const svc_shell::SntpSettings& settings() const
    {
        return settings_.value();
    }

    /// The listener of the last start, or null.
    // uses-cert: stamp GOLD A2A9-7B26-4C7F-78CC
    [[nodiscard]] svc_shell::ISntpListener* listener() const
    {
        return listener_;
    }

private:
    using Error = svc_shell::SntpError;
    std::expected<void, Error> result_;
    int starts_{0};
    std::optional<svc_shell::SntpSettings> settings_;
    svc_shell::ISntpListener* listener_{nullptr};
};

/// A monotonic clock that always shows the instant of the tests.
// uses-cert: stamp GOLD 3482-E6C3-7E9C-BC8A
class StillClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD F68D-225A-D2EC-F6B3
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return core::Instant<core::ms>{core::Delay<core::ms>{kReadAtMs}};
    }
};

}  // namespace svc_shell_test
