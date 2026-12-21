// uses-cert: stamp-file GOLD 91C7-D8E4-B6E2-615E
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
// uses-cert: stamp GOLD CDCA-8474-7BD1-050D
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
};

/// Roaming seam backed by a RoamingState.
// uses-cert: stamp GOLD 562A-7CC7-2E54-168F
class FakeEspRoamingApi final : public boot_shell::IEspRoamingApi {
public:
    /// The state the test sets and reads.
    RoamingState state;

    /// The state's link.
    // uses-cert: stamp GOLD 3C40-1EE8-89A4-B910
    [[nodiscard]] std::optional<boot::LinkInfo> linkInfo() const override
    {
        return state.link;
    }

    /// The state's nodes, or its scan code.
    [[nodiscard]] boot_shell::EspResult<std::vector<boot::ApCandidate>>
    // uses-cert: stamp GOLD BC14-469E-DB4A-B0B9
    scanJoinedNetwork() override
    {
        return boot_shell::valueOf(state.scanCode, state.nodes);
    }

    /// Records the node, or returns the state's join code.
    // uses-cert: stamp GOLD 23E0-6F0E-E423-E724
    [[nodiscard]] boot_shell::EspResult<void> joinNode(
        const boot::Bssid& bssid) override
    {
        state.joined.push_back(bssid);
        return boot_shell::statusOf(state.joinCode);
    }
};

}  // namespace boot_shell_test
