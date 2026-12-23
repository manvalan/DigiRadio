// uses-cert: stamp-file GOLD 9A87-1C8A-6545-55FA
/// @file
/// Gives an order and waits for its end.

#include "bt_api/bt_job_client.hpp"

#include <array>
#include <cstddef>
#include <utility>

#include "bt_api/bt_api_constants.hpp"

namespace bt_api {

namespace {

/// The failure of the port for each BtJobFailure, in its order.
constexpr auto kPortFailures = std::to_array<api::PortFailure>(
    {api::PortFailure::AnalogOff, api::PortFailure::NotBooted,
     api::PortFailure::Busy, api::PortFailure::Rejected,
     api::PortFailure::Timeout, api::PortFailure::Timeout,
     api::PortFailure::Unavailable});

static_assert(kPortFailures.size() ==
              std::to_underlying(bt1058::BtJobFailure::Aborted) + 1U);

// uses-cert: stamp GOLD 9A0C-9148-5658-9D8A
api::PortFailure portFailureOf(bt1058::BtJobFailure failure) noexcept
{
    return kPortFailures[static_cast<std::size_t>(
        std::to_underlying(failure))];
}

}  // namespace

// uses-cert: stamp GOLD 67D9-62BB-8C50-995A
BtJobClient::BtJobClient(bt1058::BtJobBoard& board,
                         const core::IMonotonicClock& clock,
                         boot::IDelay& delay) noexcept
    : board_(board), clock_(clock), delay_(delay)
{
}

// uses-cert: stamp GOLD AEC7-E8D0-AFE4-1C86
std::expected<bt1058::BtScanList, api::PortFailure> BtJobClient::run(
    const bt1058::BtOrder& order, core::Delay<core::ms> limit)
{
    bt1058::BtJobReceipt receipt =
        std::unexpected(bt1058::BtJobFailure::Busy);
    board_.submit(order, bt1058::BtJobOrigin::User, receipt);
    if (!receipt) {
        return std::unexpected(portFailureOf(receipt.error()));
    }
    return await(*receipt, limit);
}

// uses-cert: stamp GOLD DAF1-FEED-9EF9-7188
std::expected<bt1058::BtScanList, api::PortFailure> BtJobClient::await(
    bt1058::BtJobId id, core::Delay<core::ms> limit)
{
    const auto start = clock_.now();
    while (clock_.now() - start < limit) {
        if (const auto end = board_.collect(id)) {
            return end->transform_error(portFailureOf);
        }
        delay_.wait(kClientStep);
    }
    board_.cancel(id);
    return std::unexpected(api::PortFailure::Timeout);
}

}  // namespace bt_api
