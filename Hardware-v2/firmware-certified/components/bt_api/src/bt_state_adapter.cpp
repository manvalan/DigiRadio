// uses-cert: stamp-file GOLD 0830-02E4-F87D-C6EA
/// @file
/// The state of the module as the API reads it.

#include "bt_api/bt_state_adapter.hpp"

namespace bt_api {

namespace {

// uses-cert: stamp GOLD 8784-E00D-4158-D357
api::BtJobView jobViewOf(bt1058::BtJobActivity activity) noexcept
{
    if (activity == bt1058::BtJobActivity::Scan) {
        return api::BtJobView::Scan;
    }
    if (activity == bt1058::BtJobActivity::Connect) {
        return api::BtJobView::Connect;
    }
    return api::BtJobView::None;
}

}  // namespace

// uses-cert: stamp GOLD 8061-36CF-7862-10B9
BtStateAdapter::BtStateAdapter(const boot::BtStatusCell& status,
                               const bt1058::BtLinkStateCell& link,
                               const bt1058::BtJobBoard& board) noexcept
    : status_(status), link_(link), board_(board)
{
}

// uses-cert: stamp GOLD 3477-2D67-1389-29A7
std::expected<api::BtStatusView, api::PortFailure> BtStateAdapter::status()
    const
{
    api::BtStatusView view;
    view.module = status_.get();
    view.job = jobViewOf(board_.activity());
    view.pairing = link_.pairing() == bt1058::BtPairingState::Open
                       ? api::PairingState::Open
                       : api::PairingState::Closed;
    view.a2dp = view.job == api::BtJobView::Connect
                    ? bt1058::A2dpState::Connecting
                    : link_.a2dp();
    return view;
}

std::expected<std::vector<api::BtDeviceView>, api::PortFailure>
// uses-cert: stamp GOLD 614C-520C-967D-3D91
BtStateAdapter::paired() const
{
    return std::unexpected(api::PortFailure::NotAvailable);
}

// uses-cert: stamp GOLD 36B7-B7A6-2717-03C6
std::expected<api::A2dpCodec, api::PortFailure> BtStateAdapter::codec() const
{
    return std::unexpected(api::PortFailure::NotAvailable);
}

}  // namespace bt_api
