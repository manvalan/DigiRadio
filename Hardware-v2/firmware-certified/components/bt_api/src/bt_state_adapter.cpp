// uses-cert: stamp-file GOLD 1DC5-0BAD-5042-E003
/// @file
/// The state of the module as the API reads it.

#include "bt_api/bt_state_adapter.hpp"

namespace bt_api {

namespace {

// uses-cert: stamp GOLD 09AA-C217-6FE7-D851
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

// uses-cert: stamp GOLD 9E8B-B8AB-BE2F-A91B
BtStateAdapter::BtStateAdapter(const boot::BtStatusCell& status,
                               const bt1058::BtLinkStateCell& link,
                               const bt1058::BtJobBoard& board) noexcept
    : status_(status), link_(link), board_(board)
{
}

// uses-cert: stamp GOLD F718-9AB2-2EF2-7636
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
// uses-cert: stamp GOLD 26CA-0E8E-8A93-1448
BtStateAdapter::paired() const
{
    return std::unexpected(api::PortFailure::NotAvailable);
}

// uses-cert: stamp GOLD 9909-5F94-D789-35E4
std::expected<api::A2dpCodec, api::PortFailure> BtStateAdapter::codec() const
{
    return std::unexpected(api::PortFailure::NotAvailable);
}

}  // namespace bt_api
