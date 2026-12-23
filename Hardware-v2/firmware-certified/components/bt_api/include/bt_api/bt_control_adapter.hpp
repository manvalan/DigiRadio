// uses-cert: stamp-file GOLD 3FCB-3DE2-220F-FA72
/// @file
/// The commands of the API over the mailboxes of the module.
#pragma once

#include <expected>

#include "api/bluetooth_control.hpp"
#include "boot/bt_status.hpp"
#include "bt1058/bt1058_service.hpp"

namespace bt_api {

/// Leaves requests and answers at once: pairing Start and disconnect; the
/// other commands are not offered.
// uses-cert: stamp GOLD EEE5-F59A-F977-7A06
class BtControlAdapter final : public api::IBluetoothControl {
public:
    /// Uses the mailboxes and the status, which outlive the adapter.
    BtControlAdapter(const bt1058::BtMailboxes& mail,
                     const boot::BtStatusCell& status) noexcept;

    /// Not offered.
    [[nodiscard]] std::expected<void, api::PortFailure> power(
        api::BtPower target, core::Delay<core::ms> deadline) override;

    /// Opens the window; Stop is not offered.
    [[nodiscard]] std::expected<void, api::PortFailure> pairing(
        api::PairingRequest request) override;

    /// Leaves the order to disconnect.
    [[nodiscard]] std::expected<void, api::PortFailure> disconnect() override;

    /// Not offered.
    [[nodiscard]] std::expected<void, api::PortFailure> autoReconnect(
        api::ReconnectAttempts times) override;

    /// Not offered.
    [[nodiscard]] std::expected<void, api::PortFailure> codecs(
        api::A2dpCodecMask mask) override;

private:
    [[nodiscard]] std::expected<void, api::PortFailure> ready() const;

    bt1058::BtMailboxes mail_;
    const boot::BtStatusCell& status_;
};

}  // namespace bt_api
