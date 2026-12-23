// uses-cert: stamp-file GOLD CD47-3BE4-449A-3D4B
/// @file
/// The commands of the API.

#include "bt_api/bt_control_adapter.hpp"

namespace bt_api {

// uses-cert: stamp GOLD C14C-FCB8-B030-8F14
BtControlAdapter::BtControlAdapter(const bt1058::BtMailboxes& mail,
                                   const boot::BtStatusCell& status) noexcept
    : mail_(mail), status_(status)
{
}

// uses-cert: stamp GOLD 9B35-1BFF-B68F-92F5
std::expected<void, api::PortFailure> BtControlAdapter::power(
    api::BtPower, core::Delay<core::ms>)
{
    return std::unexpected(api::PortFailure::NotAvailable);
}

// uses-cert: stamp GOLD 60BC-3C57-AD32-A52A
std::expected<void, api::PortFailure> BtControlAdapter::pairing(
    api::PairingRequest request)
{
    if (request != api::PairingRequest::Start) {
        return std::unexpected(api::PortFailure::NotAvailable);
    }
    return ready().transform(
        [this] { mail_.pairRequest.requestOpen(); });
}

// uses-cert: stamp GOLD F58F-0133-3C0B-391B
std::expected<void, api::PortFailure> BtControlAdapter::disconnect()
{
    const auto usable = ready();
    if (!usable) {
        return usable;
    }
    bt1058::BtJobReceipt receipt =
        std::unexpected(bt1058::BtJobFailure::Busy);
    mail_.jobs.submit(bt1058::BtDisconnectOrder{},
                      bt1058::BtJobOrigin::User, receipt);
    if (!receipt) {
        return std::unexpected(api::PortFailure::Busy);
    }
    return {};
}

// uses-cert: stamp GOLD 5A53-1D57-F0BB-C427
std::expected<void, api::PortFailure> BtControlAdapter::autoReconnect(
    api::ReconnectAttempts)
{
    return std::unexpected(api::PortFailure::NotAvailable);
}

// uses-cert: stamp GOLD EAB4-54A8-69A7-B257
std::expected<void, api::PortFailure> BtControlAdapter::codecs(
    api::A2dpCodecMask)
{
    return std::unexpected(api::PortFailure::NotAvailable);
}

// uses-cert: stamp GOLD 7551-DD08-A3D8-DAAB
std::expected<void, api::PortFailure> BtControlAdapter::ready() const
{
    const boot::BtStatus now = status_.get();
    if (now == boot::BtStatus::AnalogOff) {
        return std::unexpected(api::PortFailure::AnalogOff);
    }
    if (now != boot::BtStatus::Ready) {
        return std::unexpected(api::PortFailure::NotBooted);
    }
    return {};
}

}  // namespace bt_api
