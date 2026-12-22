// uses-cert: stamp-file GOLD 944C-6967-46CC-5647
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
// uses-cert: stamp GOLD E0C5-C890-A8C2-427A
class FakeSntpApi final : public svc_shell::ISntpApi {
public:
    /// Makes the next starts fail.
    // uses-cert: stamp GOLD 73C8-4281-11E8-BCC1
    void refuse() { result_ = std::unexpected(Error::StartFailed); }

    /// Makes the next starts succeed.
    // uses-cert: stamp GOLD 42FF-9425-E811-F386
    void accept() { result_ = {}; }

    // uses-cert: stamp GOLD 7CCE-01F7-2BC9-BF93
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
    // uses-cert: stamp GOLD 6E26-EC44-AA35-9F1A
    [[nodiscard]] int starts() const { return starts_; }

    /// The settings of the last start.
    // uses-cert: stamp GOLD B629-AE73-86FF-C308
    [[nodiscard]] const svc_shell::SntpSettings& settings() const
    {
        return settings_.value();
    }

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
    std::optional<svc_shell::SntpSettings> settings_;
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
