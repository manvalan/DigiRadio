// uses-cert: stamp-file GOLD A0EF-BB4E-67CA-6FFE
/// @file
/// The hex text of a page tag.

#include "net_shell/page_tag.hpp"

#include <algorithm>

namespace net_shell {

// uses-cert: stamp GOLD ABE6-B21E-0590-B282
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

// uses-cert: stamp GOLD 1EAD-33A9-7B66-6C90
std::array<char, kQuotedTagChars> PageTag::quoted() const noexcept
{
    std::array<char, kQuotedTagChars> value{};
    value.front() = '"';
    value.back() = '"';
    const auto digits = text();
    std::ranges::copy(digits, value.begin() + 1);
    return value;
}

}  // namespace net_shell
