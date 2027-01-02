// uses-cert: stamp-file GOLD FD51-CE1E-4104-E7EB
/// @file
/// Health member telling which ways in and which saved networks the board
/// holds: only whether each is there, never its value.
#pragma once

#include <optional>

#include "ble_maint/ble_window_cell.hpp"
#include "ble_maint/password_store.hpp"
#include "boot/board_ap_secret.hpp"
#include "boot/health_section.hpp"
#include "boot/wifi_credential_source.hpp"

namespace ble_maint {

/// The records whose presence is told; all must outlive the section.
// uses-cert: stamp GOLD EBB7-5729-9556-FB3C
struct AccessRecords {
    /// Password record of the maintenance link.
    const IPasswordStore& password;
    /// Access point secret of the board.
    const boot::IBoardApSecret& apSecret;
    /// Network saved by the production.
    const boot::IWifiCredentialSource& production;
    /// Network of the safe image.
    const boot::IWifiCredentialSource& safeCopy;
};

/// The "access" member: ble_password, ap_secret, wifi_saved_production and
/// wifi_saved_safe_copy. Each is true when its record is there and can be
/// used, false when it is missing or unusable, null when its store cannot be
/// read. The records are read at each render. The "ble_window" member tells
/// whether the way in over BLE is open: "window" open or closed, "why" and
/// "cycles", the openings since the boot.
// uses-cert: stamp GOLD 064A-0B49-C38E-71B8
class AccessHealthSection final : public boot::IHealthSection {
public:
    /// Reads through the records and the window it is given, which must
    /// outlive the section.
    AccessHealthSection(const AccessRecords& records,
                        const BleWindowCell& window) noexcept;

    /// The name of the member, "access".
    [[nodiscard]] boot::SectionName name() const override;

    /// The object of the five members.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    AccessRecords records_;
    const BleWindowCell& window_;
};

}  // namespace ble_maint
