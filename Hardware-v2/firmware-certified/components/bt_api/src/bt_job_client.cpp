// uses-cert: stamp-file GOLD 5551-4141-0692-1336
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

// uses-cert: stamp GOLD F664-8D5C-968A-7FF5
api::PortFailure portFailureOf(bt1058::BtJobFailure failure) noexcept
{
    return kPortFailures[static_cast<std::size_t>(
        std::to_underlying(failure))];
}

}  // namespace

// uses-cert: stamp GOLD AB07-6C3B-FC6F-8064
BtJobClient::BtJobClient(bt1058::BtJobBoard& board,
                         const core::IMonotonicClock& clock,
                         boot::IDelay& delay) noexcept
    : board_(board), clock_(clock), delay_(delay)
{
}

// uses-cert: stamp GOLD 7FAB-A8D1-D400-C0C1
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

// uses-cert: stamp GOLD 0007-7ACD-BE99-F006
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
