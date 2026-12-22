// uses-cert: stamp-file GOLD DED0-C7B6-090C-EF9C
/// @file
/// Source of the time of the network.
#pragma once

#include <cstdint>
#include <expected>
#include <mutex>
#include <optional>

#include "core/monotonic_clock.hpp"
#include "svc/time_ports.hpp"
#include "svc_shell/sntp_api.hpp"

namespace svc_shell {

/// How the SNTP client is.
enum class SntpState : std::uint8_t { Stopped, Running, Failed };

/// Keeps the last time the SNTP client gave. Every method may be called from
/// any task; start() from one task at a time.
// uses-cert: stamp GOLD 0493-66E7-9D30-D0D7
class SntpTimeSource final : public svc::ITimeSource, public ISntpListener {
public:
    /// The client and the monotonic clock must outlive the source.
    SntpTimeSource(ISntpApi& api, const core::IMonotonicClock& clock);

    /// Starts the client, unless it is running already.
    [[nodiscard]] std::expected<void, SntpError> start();

    [[nodiscard]] std::optional<svc::TimeSample> latest() const override;

    void onTime(svc::UtcTime utc) override;

    void onInvalidTime() override;

    /// How the client is.
    [[nodiscard]] SntpState state() const;

    /// How many times of the server could not be represented.
    [[nodiscard]] std::uint32_t invalidCount() const;

private:
    /// Starts the client with the servers of the product.
    std::expected<void, SntpError> startClient();

    /// Publishes what the start gave.
    void setState(SntpState state);

    ISntpApi& api_;
    const core::IMonotonicClock& clock_;
    mutable std::mutex mutex_;
    std::optional<svc::TimeSample> latest_;
    SntpState state_{SntpState::Stopped};
    std::uint32_t invalid_{0};
};

}  // namespace svc_shell
