// uses-cert: stamp-file GOLD 857E-9D1B-0AB4-7763
/// @file
/// Gives an order to the task of the module and waits for its end.
#pragma once

#include <expected>

#include "api/port_failure.hpp"
#include "boot/delay.hpp"
#include "bt1058/bt_job_board.hpp"
#include "core/monotonic_clock.hpp"

namespace bt_api {

/// Waits on the task of its caller, never on the one of the module, in steps
/// of kClientStep.
// uses-cert: stamp GOLD 9979-722E-1DF4-BA35
class BtJobClient {
public:
    /// Uses the board, the clock and the delay, which outlive the client.
    BtJobClient(bt1058::BtJobBoard& board, const core::IMonotonicClock& clock,
                boot::IDelay& delay) noexcept;

    /// Submits the order as the user and waits at most the limit; past it
    /// the order is taken back and the answer is Timeout.
    [[nodiscard]] std::expected<bt1058::BtScanList, api::PortFailure> run(
        const bt1058::BtOrder& order, core::Delay<core::ms> limit);

private:
    [[nodiscard]] std::expected<bt1058::BtScanList, api::PortFailure> await(
        bt1058::BtJobId id, core::Delay<core::ms> limit);

    bt1058::BtJobBoard& board_;
    const core::IMonotonicClock& clock_;
    boot::IDelay& delay_;
};

}  // namespace bt_api
