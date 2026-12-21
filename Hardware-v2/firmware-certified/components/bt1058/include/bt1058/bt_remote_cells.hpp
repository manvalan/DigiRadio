// uses-cert: stamp-file GOLD E1C6-6CA3-8447-585F
/// @file
/// What passes between the tasks that serve the commands and the task of the
/// BT1058: single atomic values, so that neither side waits for the other.
#pragma once

#include <atomic>
#include <cstdint>

#include "bt1058/a2dp_tracker.hpp"
#include "bt1058/bt_module_session.hpp"

namespace bt1058 {

/// Whether the module is to be visible for pairing.
enum class BtPairing : std::uint8_t {
    /// Not visible.
    Closed,
    /// The pairing window is open.
    Open,
};

/// A request to open the pairing window, left by a command for the task of
/// the module. Requests not yet taken count as one.
// uses-cert: stamp GOLD 7630-5A65-69B7-F552
class BtPairRequestCell {
public:
    /// Starts with nothing asked.
    BtPairRequestCell() noexcept = default;

    /// Leaves the request.
    void requestOpen() noexcept;

    /// Takes the request, when there is one, and gives it to the session:
    /// each one reaches it once.
    void passTo(BtModuleSession& session, std::uint32_t nowMs) noexcept;

private:
    std::atomic<bool> openAsked_{false};
};

/// The A2DP state and the pairing window, written by the task of the module
/// and read by the commands.
// uses-cert: stamp GOLD 549B-73A3-AB13-AF27
class BtLinkStateCell {
public:
    /// Starts at Unknown and Closed.
    BtLinkStateCell() noexcept = default;

    /// Publishes both values.
    void set(A2dpState a2dp, BtPairing pairing) noexcept;

    /// The A2DP state last published.
    [[nodiscard]] A2dpState a2dp() const noexcept;

    /// The pairing window last published.
    [[nodiscard]] BtPairing pairing() const noexcept;

private:
    std::atomic<A2dpState> a2dp_{A2dpState::Unknown};
    std::atomic<BtPairing> pairing_{BtPairing::Closed};
};

}  // namespace bt1058
