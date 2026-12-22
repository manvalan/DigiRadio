// uses-cert: stamp-file GOLD 52F5-3EB3-1270-8058
/// @file
/// What passes between the tasks that serve the commands and the task of the
/// BT1058: single atomic values, so that neither side waits for the other.
#pragma once

#include <atomic>
#include <cstdint>

#include "bt1058/a2dp_tracker.hpp"
#include "bt1058/bt_module_session.hpp"
#include "core/point.hpp"

namespace bt1058 {

/// A request to open the pairing window, left by a command for the task of
/// the module. Requests not yet taken count as one.
// uses-cert: stamp GOLD DA16-D001-1B05-0D25
class BtPairRequestCell {
public:
    /// Starts with nothing asked.
    BtPairRequestCell() noexcept = default;

    /// Leaves the request.
    void requestOpen() noexcept;

    /// Takes the request, when there is one, and gives it to the session:
    /// each one reaches it once.
    void passTo(BtModuleSession& session, core::Instant<core::ms> now) noexcept;

private:
    std::atomic<bool> openAsked_{false};
};

/// The A2DP state and the pairing window, written by the task of the module
/// and read by the commands.
// uses-cert: stamp GOLD 7A87-F122-3CC5-482F
class BtLinkStateCell {
public:
    /// Starts at Unknown and Closed.
    BtLinkStateCell() noexcept = default;

    /// Publishes both values.
    void set(A2dpState a2dp, BtPairingState pairing) noexcept;

    /// The A2DP state last published.
    [[nodiscard]] A2dpState a2dp() const noexcept;

    /// The pairing window last published.
    [[nodiscard]] BtPairingState pairing() const noexcept;

private:
    std::atomic<A2dpState> a2dp_{A2dpState::Unknown};
    std::atomic<BtPairingState> pairing_{BtPairingState::Closed};
};

}  // namespace bt1058
