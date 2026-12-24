// uses-cert: stamp-file GOLD 1CE1-54C3-9363-827D
/// @file
/// Maintenance password implementation: parsed once, wiped when released.
#include "ble_maint/maintenance_password.hpp"

#include <algorithm>
#include <cstddef>
#include <expected>
#include <string_view>

namespace ble_maint {

// uses-cert: stamp GOLD 4DCB-5246-419D-D9B8
std::expected<MaintenancePassword, PasswordError> MaintenancePassword::create(
    std::string_view text)
{
    const std::expected<void, PasswordError> verdict = checkText(text);
    if (!verdict) {
        return std::unexpected(verdict.error());
    }
    return MaintenancePassword(text);
}

// uses-cert: stamp GOLD 19AA-2D7F-3009-8020
std::string_view MaintenancePassword::reveal() const
{
    return std::string_view(text_.data(), length_);
}

// uses-cert: stamp GOLD 4453-9908-20E0-D888
MaintenancePassword::~MaintenancePassword()
{
    wipe();
}

// uses-cert: stamp GOLD 8193-FF52-711C-EBE6
MaintenancePassword::MaintenancePassword(MaintenancePassword&& other) noexcept
    : text_(other.text_), length_(other.length_)
{
    other.wipe();
}

// uses-cert: stamp GOLD E591-92C6-24A8-FCCC
MaintenancePassword& MaintenancePassword::operator=(
    MaintenancePassword&& other) noexcept
{
    if (this != &other) {
        text_ = other.text_;
        length_ = other.length_;
        other.wipe();
    }
    return *this;
}

// uses-cert: stamp GOLD 8F0D-1D5E-7AFF-46B0
MaintenancePassword::MaintenancePassword(std::string_view validText)
    : text_{}, length_(validText.size())
{
    std::copy(validText.begin(), validText.end(), text_.begin());
}

// uses-cert: stamp GOLD 644E-F26B-D679-ED60
std::expected<void, PasswordError> MaintenancePassword::checkText(
    std::string_view text)
{
    if (text.size() < kMinPasswordBytes) {
        return std::unexpected(PasswordError::TooShort);
    }
    if (text.size() > kMaxPasswordBytes) {
        return std::unexpected(PasswordError::TooLong);
    }
    if (!allPrintable(text)) {
        return std::unexpected(PasswordError::NotPrintable);
    }
    return {};
}

// uses-cert: stamp GOLD 4D22-C791-A101-5FA1
bool MaintenancePassword::allPrintable(std::string_view text)
{
    return std::all_of(text.begin(), text.end(), isPrintable);
}

// uses-cert: stamp GOLD 83B0-7499-DF7F-4B04
bool MaintenancePassword::isPrintable(char byte)
{
    const auto value = static_cast<unsigned char>(byte);
    return value >= kFirstPrintable && value <= kLastPrintable;
}

// uses-cert: stamp GOLD E129-AD53-F46D-7123
void MaintenancePassword::wipe() noexcept
{
    // Volatile stores are not optimised away, so the bytes really are erased.
    volatile char* bytes = text_.data();
    for (std::size_t index = 0; index < kMaxPasswordBytes; ++index) {
        bytes[index] = '\0';
    }
    length_ = 0;
}

}  // namespace ble_maint
