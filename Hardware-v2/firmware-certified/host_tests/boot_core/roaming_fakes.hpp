// uses-cert: stamp-file GOLD 269E-DCDF-5544-D0C1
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
// uses-cert: stamp GOLD C836-D5FF-8DD1-105B
struct StationLog {
    /// Scans requested.
    int scans{0};
    /// Nodes asked to move to.
    std::vector<boot::Bssid> moves{};
    /// Times the pinned node was released.
    int releases{0};
};

/// A station with a fixed link and a fixed scan result.
// uses-cert: stamp GOLD 78F2-7D3C-C26D-C2B3
class FakeStation final : public boot::IWifiRoaming {
public:
    /// Records its calls in the log.
    // uses-cert: stamp GOLD 56A8-CF76-24A1-A6D5
    FakeStation(StationLog& log, std::optional<boot::LinkInfo> link) noexcept
        : log_(log), link_(link)
    {
    }

    /// Nodes that the next scans return.
    // uses-cert: stamp GOLD 96FE-909E-7D8B-AFD6
    void seeNodes(std::vector<boot::ApCandidate> nodes)
    {
        nodes_ = std::move(nodes);
    }

    /// Changes the link the station reports.
    // uses-cert: stamp GOLD EFA8-9C8E-356E-F098
    void moveLinkTo(std::optional<boot::LinkInfo> link) { link_ = link; }

    /// Makes scans fail with the given error.
    // uses-cert: stamp GOLD 29A9-BEAD-8095-EA3F
    void failScans(boot::BootError error) { scanError_ = error; }

    /// Lets the next scans succeed again.
    // uses-cert: stamp GOLD 5369-8E21-2D95-F1C3
    void freeScans() { scanError_.reset(); }

    /// Makes moves fail with the given error.
    // uses-cert: stamp GOLD DA85-C442-3B7E-DA56
    void failMoves(boot::BootError error) { moveError_ = error; }

    /// Lets the next moves succeed again.
    // uses-cert: stamp GOLD 9735-8838-41C0-4F8F
    void freeMoves() { moveError_.reset(); }

    /// The fixed link.
    // uses-cert: stamp GOLD 44C4-1BEC-EF65-5455
    [[nodiscard]] std::optional<boot::LinkInfo> linkInfo() const override
    {
        return link_;
    }

    /// The fixed nodes, or the error.
    [[nodiscard]] std::expected<std::vector<boot::ApCandidate>,
                                boot::BootError>
    // uses-cert: stamp GOLD 3710-1792-93D2-BEDB
    scan() override
    {
        ++log_.scans;
        if (scanError_) {
            return std::unexpected(*scanError_);
        }
        return nodes_;
    }

    /// Records the move, or fails.
    // uses-cert: stamp GOLD 492E-787A-FDB3-5C55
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
    // uses-cert: stamp GOLD 0EA4-E74D-F1A1-7198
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
// uses-cert: stamp GOLD BEC8-D0DE-2832-F29C
class FakeOta final : public boot::IOtaState {
public:
    /// Makes the update look as running.
    // uses-cert: stamp GOLD BA2D-692E-77FC-5064
    void startUpdate() noexcept { running_ = true; }

    /// The value set by the test.
    // uses-cert: stamp GOLD F36B-24F2-08FC-B181
    [[nodiscard]] bool inProgress() const override { return running_; }

private:
    bool running_{false};
};

}  // namespace roam_test
