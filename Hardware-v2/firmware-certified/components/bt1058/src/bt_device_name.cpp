// uses-cert: stamp-file GOLD 3B67-E4C4-8E03-5781
/// @file
/// Checks of a BT1058 device name.

#include "bt1058/bt_device_name.hpp"

#include <algorithm>
#include <expected>
#include <string>
#include <string_view>

#include "bt1058/bt_constants.hpp"

namespace bt1058 {

namespace {

// uses-cert: stamp GOLD 9572-F815-D243-BC8A
bool isAllowed(char character) noexcept
{
    return character >= kBtFirstPrintable && character <= kBtLastPrintable &&
           character != kBtFieldSeparator;
}

}  // namespace

// uses-cert: stamp GOLD DC24-C23E-CF9E-BF0E
std::expected<BtDeviceName, BtNameError> BtDeviceName::create(
    std::string_view text)
{
    if (text.empty()) {
        return std::unexpected(BtNameError::Empty);
    }
    if (text.size() > kBtNameMaxBytes) {
        return std::unexpected(BtNameError::TooLong);
    }
    if (!std::ranges::all_of(text, isAllowed)) {
        return std::unexpected(BtNameError::BadCharacter);
    }
    return BtDeviceName(text);
}

// uses-cert: stamp GOLD F759-0C20-66DD-5A31
std::string_view BtDeviceName::text() const noexcept { return text_; }

// uses-cert: stamp GOLD 9703-43C8-1E4A-775D
BtDeviceName::BtDeviceName(std::string_view text) : text_(text) {}

}  // namespace bt1058
