// uses-cert: stamp-file GOLD 1DA3-D835-0048-8FA3
/// @file
/// The bytes of the power member of the health card.
#include "power/health_text.hpp"

#include "boot/json_constants.hpp"
#include "power/power_health_constants.hpp"

namespace power {

// uses-cert: stamp GOLD 5027-0A96-0B08-8B94
std::string hexOf(ChargerByte byte)
{
    std::string text{kHexPrefix};
    text += boot::kJsonHexDigits[byte.value() >> kHexDigitBits];
    text += boot::kJsonHexDigits[byte.value() & kLowDigitMask];
    return text;
}

}  // namespace power
