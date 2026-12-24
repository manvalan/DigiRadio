// uses-cert: stamp-file GOLD 02CF-5723-1072-8E40
/// @file
/// Password request: flat JSON in, two valid passwords out.

#include "ble_maint/password_request.hpp"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include "ble_maint/flat_json.hpp"

namespace ble_maint {

namespace {

/// Key of the password to store.
constexpr std::string_view kPasswordKey = "password";

/// Key of the password stored now.
constexpr std::string_view kCurrentKey = "current";

/// True when every key of the request is one of the two known keys.
// uses-cert: stamp GOLD 2A8D-F314-7FEA-FB98
bool onlyKnownKeys(const std::vector<JsonField>& fields)
{
    return std::all_of(fields.begin(), fields.end(), [](const JsonField& f) {
        return f.key == kPasswordKey || f.key == kCurrentKey;
    });
}

/// The current password when the request has one, nothing otherwise.
std::expected<std::optional<MaintenancePassword>, PasswordRequestError>
// uses-cert: stamp GOLD BFA5-6818-4DF5-2A04
currentOf(const std::vector<JsonField>& fields)
{
    const std::string* text = findValue(fields, kCurrentKey);
    if (text == nullptr) {
        return std::optional<MaintenancePassword>{};
    }
    auto current = MaintenancePassword::create(*text);
    if (!current) {
        return std::unexpected(PasswordRequestError::InvalidCurrent);
    }
    return std::optional<MaintenancePassword>(std::move(*current));
}

/// The password to store.
// uses-cert: stamp GOLD 17A3-75EE-919D-CDFA
std::expected<MaintenancePassword, PasswordRequestError> passwordOf(
    const std::vector<JsonField>& fields)
{
    const std::string* text = findValue(fields, kPasswordKey);
    if (text == nullptr) {
        return std::unexpected(PasswordRequestError::MissingPassword);
    }
    auto password = MaintenancePassword::create(*text);
    if (!password) {
        return std::unexpected(PasswordRequestError::InvalidPassword);
    }
    return std::move(*password);
}

}  // namespace

// uses-cert: stamp GOLD 1C8D-07CE-E349-AA00
std::expected<PasswordRequest, PasswordRequestError> parsePasswordRequest(
    std::string_view json)
{
    const auto fields = parseFlatObject(json);
    if (!fields || !onlyKnownKeys(*fields)) {
        return std::unexpected(PasswordRequestError::Malformed);
    }
    auto password = passwordOf(*fields);
    if (!password) {
        return std::unexpected(password.error());
    }
    auto current = currentOf(*fields);
    if (!current) {
        return std::unexpected(current.error());
    }
    return PasswordRequest{std::move(*password), std::move(*current)};
}

}  // namespace ble_maint
