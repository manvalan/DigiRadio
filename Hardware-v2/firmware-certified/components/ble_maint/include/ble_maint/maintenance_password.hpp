// uses-cert: stamp-file GOLD A44F-4360-46BD-7B90
/// @file
/// Maintenance password received over BLE: parsed once, then guarded.
#pragma once

#include <array>
#include <cstddef>
#include <expected>
#include <string_view>

#include "ble_maint/ble_constants.hpp"

namespace ble_maint {

/// Reasons a text is refused as a maintenance password.
enum class PasswordError {
    /// Fewer bytes than kMinPasswordBytes.
    TooShort,
    /// More bytes than kMaxPasswordBytes.
    TooLong,
    /// A byte outside the printable ASCII range.
    NotPrintable,
};

/// A maintenance password that is valid by construction. It is move-only,
/// can be read only through reveal(), and erases its bytes when destroyed,
/// so that it never leaks through a copy, a stream or a log.
// uses-cert: stamp GOLD B936-1C24-03D3-2306
class MaintenancePassword {
public:
    /// Parses the text; refuses it when its length or alphabet is wrong.
    static std::expected<MaintenancePassword, PasswordError> create(
        std::string_view text);

    /// The only way to read the password, reserved to the SRP check.
    std::string_view reveal() const;

    /// Erases the buffer, so the password does not outlive its use.
    ~MaintenancePassword();

    /// Copies are refused: every copy would be one more place to erase.
    MaintenancePassword(const MaintenancePassword&) = delete;

    /// Copies are refused: every copy would be one more place to erase.
    MaintenancePassword& operator=(const MaintenancePassword&) = delete;

    /// Moves the bytes and erases the source.
    MaintenancePassword(MaintenancePassword&& other) noexcept;

    /// Moves the bytes and erases the source.
    MaintenancePassword& operator=(MaintenancePassword&& other) noexcept;

private:
    explicit MaintenancePassword(std::string_view validText);

    static std::expected<void, PasswordError> checkText(
        std::string_view text);
    static bool allPrintable(std::string_view text);
    static bool isPrintable(char byte);
    void wipe() noexcept;

    std::array<char, kMaxPasswordBytes> text_;
    std::size_t length_;
};

}  // namespace ble_maint
