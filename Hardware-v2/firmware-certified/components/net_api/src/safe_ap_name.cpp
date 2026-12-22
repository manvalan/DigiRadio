// uses-cert: stamp-file GOLD 43DC-03AC-8B28-93C5
/// @file
/// Builds the name of the safe access point.

#include "api/safe_ap_name.hpp"

#include <string_view>

#include "api/bluetooth_constants.hpp"
#include "api/release_constants.hpp"

namespace api {

// uses-cert: stamp GOLD B353-BFAF-809F-AD6A
SafeApName SafeApName::ofSoftApMac(const core::MacAddress& mac)
{
    constexpr std::string_view digits{kUpperHexDigits};
    std::string text{kSafeApPrefix};
    const auto& bytes = mac.bytes();
    for (std::size_t index = bytes.size() - kSafeApMacBytes;
         index < bytes.size(); ++index) {
        text += digits[bytes[index] / digits.size()];
        text += digits[bytes[index] % digits.size()];
    }
    return SafeApName(std::move(text));
}

}  // namespace api
