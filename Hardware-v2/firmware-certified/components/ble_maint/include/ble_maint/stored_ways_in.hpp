// uses-cert: stamp-file GOLD 9989-E6D3-E2E7-8125
/// @file
/// The stored ways into the board, read from the two records of its password.
#pragma once

#include "ble_maint/password_store.hpp"
#include "boot/board_ap_secret.hpp"
#include "boot/no_access_path_policy.hpp"

namespace ble_maint {

/// Answers WaysIn::None only when both ways are surely missing: no record of
/// the maintenance password, or one this firmware cannot use, and no access
/// point secret, or one that breaks its rules. A store that cannot be read
/// does not count as missing.
// uses-cert: stamp GOLD 40CB-1FB7-8549-DEEA
class StoredWaysIn final : public boot::IStoredWaysIn {
public:
    /// Reads through the two sources, which must outlive it.
    StoredWaysIn(const IPasswordStore& records,
                 const boot::IBoardApSecret& secret) noexcept;

    /// What the board holds now.
    [[nodiscard]] boot::WaysIn look() const override;

private:
    const IPasswordStore& records_;
    const boot::IBoardApSecret& secret_;
};

}  // namespace ble_maint
