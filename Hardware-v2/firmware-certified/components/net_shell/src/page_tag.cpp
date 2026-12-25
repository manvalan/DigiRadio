// uses-cert: stamp-file GOLD CC11-583B-8433-EB0E
/// @file
/// The hex text of a page tag.

#include "net_shell/page_tag.hpp"

namespace net_shell {

// uses-cert: stamp GOLD FE88-900F-2BBF-7A44
std::array<char, kPageTagDigits> PageTag::text() const noexcept
{
    std::array<char, kPageTagDigits> digits{};
    std::uint32_t rest = crc_;
    for (auto at = digits.rbegin(); at != digits.rend(); ++at) {
        *at = kHexDigits[rest & kHexDigitMask];
        rest >>= kHexDigitBits;
    }
    return digits;
}

}  // namespace net_shell
