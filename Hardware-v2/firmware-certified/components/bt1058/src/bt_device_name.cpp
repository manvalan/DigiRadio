// uses-cert: stamp-file GOLD BC83-2314-1FFD-D523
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

// uses-cert: stamp GOLD 7E0B-DD30-32D6-E71D
bool isAllowed(char character) noexcept
{
    return character >= kBtFirstPrintable && character <= kBtLastPrintable &&
           character != kBtFieldSeparator;
}

}  // namespace

// uses-cert: stamp GOLD E147-5683-E406-5E28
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

// uses-cert: stamp GOLD 18E9-63A1-DE70-E7C3
std::string_view BtDeviceName::text() const noexcept { return text_; }

// uses-cert: stamp GOLD F570-7726-D63C-1994
BtDeviceName::BtDeviceName(std::string_view text) : text_(text) {}

}  // namespace bt1058
