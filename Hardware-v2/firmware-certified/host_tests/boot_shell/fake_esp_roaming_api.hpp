// uses-cert: stamp-file GOLD 1E0F-9CA5-2F6B-8F19
/// @file
/// Fake roaming seam of the boot-shell tests, driven by a state the test owns.
#pragma once

#include <optional>
#include <vector>

#include "boot_shell/esp_roaming_api.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"

namespace boot_shell_test {

/// Everything the tests set and read on the fake roaming seam.
// uses-cert: stamp GOLD 0F26-B2F9-73FF-B716
struct RoamingState {
    /// The link the seam reports.
    std::optional<boot::LinkInfo> link;
    /// The nodes of a scan.
    std::vector<boot::ApCandidate> nodes;
    /// Code returned by the scan.
    boot_shell::EspCode scanCode = boot_shell::kEspOk;
    /// Code returned by the move.
    boot_shell::EspCode joinCode = boot_shell::kEspOk;
    /// Nodes asked to move to.
    std::vector<boot::Bssid> joined;
    /// Code returned by the release of the pin.
    boot_shell::EspCode releaseCode = boot_shell::kEspOk;
    /// Times the pin was released.
    int releases = 0;
};

/// Roaming seam backed by a RoamingState.
// uses-cert: stamp GOLD EB55-FC46-9299-3607
class FakeEspRoamingApi final : public boot_shell::IEspRoamingApi {
public:
    /// The state the test sets and reads.
    RoamingState state;

    /// The state's link.
    // uses-cert: stamp GOLD 3268-315C-F492-947F
    [[nodiscard]] std::optional<boot::LinkInfo> linkInfo() const override
    {
        return state.link;
    }

    /// The state's nodes, or its scan code.
    [[nodiscard]] boot_shell::EspResult<std::vector<boot::ApCandidate>>
    // uses-cert: stamp GOLD 902E-DF36-D0E5-6ECB
    scanJoinedNetwork() override
    {
        return boot_shell::valueOf(state.scanCode, state.nodes);
    }

    /// Records the node, or returns the state's join code.
    // uses-cert: stamp GOLD 3607-72F5-718B-2CF9
    [[nodiscard]] boot_shell::EspResult<void> joinNode(
        const boot::Bssid& bssid) override
    {
        state.joined.push_back(bssid);
        return boot_shell::statusOf(state.joinCode);
    }

    /// Counts the release, or returns the state's release code.
    // uses-cert: stamp GOLD 208E-2B27-9156-0C5A
    [[nodiscard]] boot_shell::EspResult<void> releaseNode() override
    {
        ++state.releases;
        return boot_shell::statusOf(state.releaseCode);
    }
};

}  // namespace boot_shell_test
