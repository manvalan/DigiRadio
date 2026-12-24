// uses-cert: stamp-file GOLD EECF-6733-9434-1EE9
/// @file
/// An HTTPS client that plays a chosen answer and lets time pass.
#pragma once

#include <algorithm>
#include <cstddef>
#include <optional>
#include <span>
#include <string>

#include "boot_shell/esp_site_api.hpp"
#include "fake_timing_apis.hpp"
#include "site_test_constants.hpp"

namespace boot_shell_test {

/// What the client is asked and how far it has got.
// uses-cert: stamp GOLD 3962-65E7-A802-6F84
struct SiteTraffic {
    /// Keeps the address of one request.
    // uses-cert: stamp GOLD BBFB-19A6-547D-D1D2
    void noteOpen(const std::string& asked) { url = asked; }

    /// Counts bytes handed to the caller.
    // uses-cert: stamp GOLD 17D3-9F4E-9015-2915
    void noteRead(std::size_t count) { served += count; }

    /// The address asked.
    std::string url;
    /// Bytes of the body already read.
    std::size_t served = 0;
    /// Requests closed.
    int closed = 0;
};

/// Serves one status and body; each call takes `step` of the timeline.
// uses-cert: stamp GOLD 8105-BA9D-65F0-434E
class FakeEspSiteApi final : public boot_shell::IEspSiteApi {
public:
    /// Lets time pass on the timeline, which must outlive the fake.
    // uses-cert: stamp GOLD 4EFE-40B9-1DDE-DAEB
    explicit FakeEspSiteApi(FakeTimeline& time) : time_(time) {}

    /// The status, or the failure of the connection.
    boot_shell::EspResult<std::uint16_t> status = kServedStatus;
    /// The body served.
    std::string body;
    /// Failure of every read, when set.
    std::optional<boot_shell::EspCode> readFailure;
    /// Whether the body ends where the server said it would.
    bool whole = true;
    /// Time each network call takes.
    core::Delay<core::ms> step{0};
    /// What was asked.
    SiteTraffic traffic;

    /// The scripted status.
    // uses-cert: stamp GOLD 088A-03E7-6F1E-CF3C
    [[nodiscard]] boot_shell::EspResult<std::uint16_t> open(
        const std::string& url, core::Delay<core::ms>) override
    {
        traffic.noteOpen(url);
        time_.wait(step);
        return status;
    }

    /// The next part of the body.
    // uses-cert: stamp GOLD 5BB2-94EC-BEB4-79EC
    [[nodiscard]] boot_shell::EspResult<std::size_t> read(
        std::span<std::byte> into, core::Delay<core::ms>) override
    {
        time_.wait(step);
        if (readFailure) {
            return std::unexpected(*readFailure);
        }
        const std::size_t count =
            body.copy(reinterpret_cast<char*>(into.data()), into.size(),
                      traffic.served);
        traffic.noteRead(count);
        return count;
    }

    /// The scripted completeness.
    // uses-cert: stamp GOLD 1740-BF20-EE8A-A585
    [[nodiscard]] bool isComplete() const override { return whole; }

    /// Counts the close.
    // uses-cert: stamp GOLD 450C-5946-4CF4-0565
    void close() override { ++traffic.closed; }

private:
    FakeTimeline& time_;
};

}  // namespace boot_shell_test
