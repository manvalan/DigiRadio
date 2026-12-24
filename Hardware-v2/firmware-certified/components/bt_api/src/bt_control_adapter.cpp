// uses-cert: stamp-file GOLD 2C28-9B83-41E4-F6D6
/// @file
/// The commands of the API.

#include "bt_api/bt_control_adapter.hpp"

namespace bt_api {

// uses-cert: stamp GOLD 42FA-200B-7F7B-F498
BtControlAdapter::BtControlAdapter(const bt1058::BtMailboxes& mail,
                                   const boot::BtStatusCell& status) noexcept
    : mail_(mail), status_(status)
{
}

// uses-cert: stamp GOLD FBBB-E695-AE39-B520
std::expected<void, api::PortFailure> BtControlAdapter::power(
    api::BtPower, core::Delay<core::ms>)
{
    return std::unexpected(api::PortFailure::NotAvailable);
}

// uses-cert: stamp GOLD BB26-F843-69A4-F007
std::expected<void, api::PortFailure> BtControlAdapter::pairing(
    api::PairingRequest request)
{
    if (request != api::PairingRequest::Start) {
        return std::unexpected(api::PortFailure::NotAvailable);
    }
    return ready().transform(
        [this] { mail_.pairRequest.requestOpen(); });
}

// uses-cert: stamp GOLD 671B-6B14-CA1E-9456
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

// uses-cert: stamp GOLD EB71-8CA6-8300-5AF3
std::expected<void, api::PortFailure> BtControlAdapter::autoReconnect(
    api::ReconnectAttempts)
{
    return std::unexpected(api::PortFailure::NotAvailable);
}

// uses-cert: stamp GOLD 5DD0-C5C4-54AC-6D08
std::expected<void, api::PortFailure> BtControlAdapter::codecs(
    api::A2dpCodecMask)
{
    return std::unexpected(api::PortFailure::NotAvailable);
}

// uses-cert: stamp GOLD 361C-2A8A-3536-3A05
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
