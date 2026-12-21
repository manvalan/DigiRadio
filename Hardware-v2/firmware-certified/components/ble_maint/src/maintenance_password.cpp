// uses-cert: stamp-file GOLD 50C4-273D-B163-3901
/// @file
/// Maintenance password implementation: parsed once, wiped when released.
#include "ble_maint/maintenance_password.hpp"

#include <algorithm>
#include <cstddef>
#include <expected>
#include <string_view>

namespace ble_maint {

// uses-cert: stamp GOLD 2A81-A0C1-B268-2C0B
std::expected<MaintenancePassword, PasswordError> MaintenancePassword::create(
    std::string_view text)
{
    const std::expected<void, PasswordError> verdict = checkText(text);
    if (!verdict) {
        return std::unexpected(verdict.error());
    }
    return MaintenancePassword(text);
}

// uses-cert: stamp GOLD 3B71-5DBD-2715-F48B
std::string_view MaintenancePassword::reveal() const
{
    return std::string_view(text_.data(), length_);
}

// uses-cert: stamp GOLD DB4F-1C3B-BE49-C7D8
MaintenancePassword::~MaintenancePassword()
{
    wipe();
}

// uses-cert: stamp GOLD 64FD-EF18-CC93-3E51
MaintenancePassword::MaintenancePassword(MaintenancePassword&& other) noexcept
    : text_(other.text_), length_(other.length_)
{
    other.wipe();
}

// uses-cert: stamp GOLD 4FCA-1078-B411-B0E3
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

// uses-cert: stamp GOLD 4149-8A38-8757-2FE9
MaintenancePassword::MaintenancePassword(std::string_view validText)
    : text_{}, length_(validText.size())
{
    std::copy(validText.begin(), validText.end(), text_.begin());
}

// uses-cert: stamp GOLD 79A2-5BB1-B314-C78B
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

// uses-cert: stamp GOLD 69EF-FF3D-CA42-CD2F
bool MaintenancePassword::allPrintable(std::string_view text)
{
    return std::all_of(text.begin(), text.end(), isPrintable);
}

// uses-cert: stamp GOLD F76D-569A-77D3-6DCC
bool MaintenancePassword::isPrintable(char byte)
{
    const auto value = static_cast<unsigned char>(byte);
    return value >= kFirstPrintable && value <= kLastPrintable;
}

// uses-cert: stamp GOLD B6E3-59ED-6E50-1B57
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
