// uses-cert: stamp-file GOLD C405-D5C5-B577-520F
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
// uses-cert: stamp GOLD EA07-A33F-4D7F-F3BB
struct SiteTraffic {
    /// Keeps the address of one request.
    // uses-cert: stamp GOLD 1A90-6FA5-E4B7-7D60
    void noteOpen(const std::string& asked) { url = asked; }

    /// Counts bytes handed to the caller.
    // uses-cert: stamp GOLD 65EA-39E6-C0DE-1101
    void noteRead(std::size_t count) { served += count; }

    /// The address asked.
    std::string url;
    /// Bytes of the body already read.
    std::size_t served = 0;
    /// Requests closed.
    int closed = 0;
};

/// Serves one status and body; each call takes `step` of the timeline.
// uses-cert: stamp GOLD A1EF-803D-D92A-70C2
class FakeEspSiteApi final : public boot_shell::IEspSiteApi {
public:
    /// Lets time pass on the timeline, which must outlive the fake.
    // uses-cert: stamp GOLD A451-22C8-3978-4CBC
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
    // uses-cert: stamp GOLD 6AC9-A0C1-63CD-AAA5
    [[nodiscard]] boot_shell::EspResult<std::uint16_t> open(
        const std::string& url, core::Delay<core::ms>) override
    {
        traffic.noteOpen(url);
        time_.wait(step);
        return status;
    }

    /// The next part of the body.
    // uses-cert: stamp GOLD A0BE-DA1D-4766-383B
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
    // uses-cert: stamp GOLD FBD6-044A-E4EF-EB55
    [[nodiscard]] bool isComplete() const override { return whole; }

    /// Counts the close.
    // uses-cert: stamp GOLD 5224-51DA-16D1-ABED
    void close() override { ++traffic.closed; }

private:
    FakeTimeline& time_;
};

}  // namespace boot_shell_test
