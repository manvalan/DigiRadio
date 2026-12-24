// uses-cert: stamp-file GOLD AE43-44E2-3DB0-0960
/// @file
/// The request that sets or changes the maintenance password.
#pragma once

#include <expected>
#include <optional>
#include <string_view>

#include "ble_maint/maintenance_password.hpp"

namespace ble_maint {

/// Why a password request is refused. The values carry no text, so no error
/// can leak what the sender wrote.
enum class PasswordRequestError {
    /// Not a flat JSON object with only the known keys.
    Malformed,
    /// The key "password" is missing.
    MissingPassword,
    /// The new password breaks the rules of the password.
    InvalidPassword,
    /// The current password breaks the rules, so it cannot be the stored one.
    InvalidCurrent,
};

/// The two passwords of a request, each one valid by construction.
// uses-cert: stamp GOLD 12A2-DB0F-8B17-ADD2
struct PasswordRequest {
    /// The password to store.
    MaintenancePassword password;
    /// The password stored now; absent when the client gave none.
    std::optional<MaintenancePassword> current;
};

/// Turns `{"password":"..","current":".."}` into a request; "current" is
/// optional.
[[nodiscard]] std::expected<PasswordRequest, PasswordRequestError>
parsePasswordRequest(std::string_view json);

}  // namespace ble_maint
