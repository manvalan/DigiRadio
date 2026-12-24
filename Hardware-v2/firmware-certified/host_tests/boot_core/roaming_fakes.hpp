// uses-cert: stamp-file GOLD ED9E-8483-12B8-333E
/// @file
/// Fakes of the station and of the update state for the roaming tests.
#pragma once

#include <expected>
#include <optional>
#include <string>
#include <vector>

#include "boot/wifi_roaming.hpp"

namespace roam_test {

/// What the fake station was asked, kept outside the fake.
// uses-cert: stamp GOLD 3123-C273-08D6-7082
struct StationLog {
    /// Scans requested.
    int scans{0};
    /// Nodes asked to move to.
    std::vector<boot::Bssid> moves{};
    /// Times the pinned node was released.
    int releases{0};
};

/// A station with a fixed link and a fixed scan result.
// uses-cert: stamp GOLD A6DD-81F9-A8AC-6234
class FakeStation final : public boot::IWifiRoaming {
public:
    /// Records its calls in the log.
    // uses-cert: stamp GOLD FAFC-ADD9-C197-4227
    FakeStation(StationLog& log, std::optional<boot::LinkInfo> link) noexcept
        : log_(log), link_(link)
    {
    }

    /// Nodes that the next scans return.
    // uses-cert: stamp GOLD 5D43-5479-C5EC-A891
    void seeNodes(std::vector<boot::ApCandidate> nodes)
    {
        nodes_ = std::move(nodes);
    }

    /// Changes the link the station reports.
    // uses-cert: stamp GOLD 9876-1484-2958-6B64
    void moveLinkTo(std::optional<boot::LinkInfo> link) { link_ = link; }

    /// Makes scans fail with the given error.
    // uses-cert: stamp GOLD 140F-FF1A-141B-FFB8
    void failScans(boot::BootError error) { scanError_ = error; }

    /// Lets the next scans succeed again.
    // uses-cert: stamp GOLD 2FD3-5039-0CEE-0ECC
    void freeScans() { scanError_.reset(); }

    /// Makes moves fail with the given error.
    // uses-cert: stamp GOLD 50CB-F06A-B6B4-2752
    void failMoves(boot::BootError error) { moveError_ = error; }

    /// Lets the next moves succeed again.
    // uses-cert: stamp GOLD F74F-C9A7-26A0-4E4A
    void freeMoves() { moveError_.reset(); }

    /// The fixed link.
    // uses-cert: stamp GOLD 3F5C-87F1-5E7D-24CE
    [[nodiscard]] std::optional<boot::LinkInfo> linkInfo() const override
    {
        return link_;
    }

    /// The fixed nodes, or the error.
    [[nodiscard]] std::expected<std::vector<boot::ApCandidate>,
                                boot::BootError>
    // uses-cert: stamp GOLD D594-46A3-F8C9-D45C
    scan() override
    {
        ++log_.scans;
        if (scanError_) {
            return std::unexpected(*scanError_);
        }
        return nodes_;
    }

    /// Records the move, or fails.
    // uses-cert: stamp GOLD 7CBA-7468-960F-F635
    [[nodiscard]] std::expected<void, boot::BootError> connectTo(
        const boot::Bssid& bssid) override
    {
        if (moveError_) {
            return std::unexpected(*moveError_);
        }
        log_.moves.push_back(bssid);
        return {};
    }

    /// Counts the release of the pinned node.
    // uses-cert: stamp GOLD 687C-B16B-A9A0-5C15
    [[nodiscard]] std::expected<void, boot::BootError> releaseNode() override
    {
        ++log_.releases;
        return {};
    }

private:
    StationLog& log_;
    std::optional<boot::LinkInfo> link_;
    std::vector<boot::ApCandidate> nodes_{};
    std::optional<boot::BootError> scanError_{};
    std::optional<boot::BootError> moveError_{};
};

/// An update state that is set by the test.
// uses-cert: stamp GOLD 650D-1D65-74DB-121C
class FakeOta final : public boot::IOtaState {
public:
    /// Makes the update look as running.
    // uses-cert: stamp GOLD 9478-8D12-F690-7151
    void startUpdate() noexcept { running_ = true; }

    /// The value set by the test.
    // uses-cert: stamp GOLD D249-6F9E-371C-E2B6
    [[nodiscard]] bool inProgress() const override { return running_; }

private:
    bool running_{false};
};

}  // namespace roam_test
