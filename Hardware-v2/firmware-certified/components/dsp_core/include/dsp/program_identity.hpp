// uses-cert: stamp-file GOLD 8F6B-14BA-8233-93A2
/// @file
/// Which program an image is: the SHA-256 of its bytes.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

#include "core/fixed_bytes.hpp"
#include "dsp/dsp_image_constants.hpp"
#include "dsp/dsp_program_file_constants.hpp"

namespace dsp {

/// Family of the program identities.
// uses-cert: stamp GOLD A31B-C384-2EC3-68C1
struct ProgramIdentityTag {
    /// Bytes of an identity.
    static constexpr std::size_t kLength = kProgramIdentityBytes;
};

/// The SHA-256 of a program image.
using ProgramIdentity = core::FixedBytes<ProgramIdentityTag>;

/// The byte written by two hexadecimal digits, high digit first.
// uses-cert: stamp GOLD 7CCA-BE4B-48D4-DF79
[[nodiscard]] constexpr std::optional<std::uint8_t> parseDigestByte(
    std::string_view pair) noexcept
{
    const std::size_t high = kDigestDigits.find(pair.front());
    const std::size_t low = kDigestDigits.find(pair.back());
    if (high == std::string_view::npos || low == std::string_view::npos) {
        return std::nullopt;
    }
    return static_cast<std::uint8_t>((high << kDigestDigitBits) | low);
}

/// The identity written by a digest text, lower case; none when the text
/// is not the digest of a SHA-256.
// uses-cert: stamp GOLD 8B84-4F5D-4FE8-A956
[[nodiscard]] constexpr std::optional<ProgramIdentity> parseProgramIdentity(
    std::string_view text) noexcept
{
    std::array<std::uint8_t, kProgramIdentityBytes> raw{};
    if (text.size() != raw.size() * 2) {
        return std::nullopt;
    }
    for (std::size_t at = 0; at < raw.size(); ++at) {
        const auto byte = parseDigestByte(text.substr(at * 2, 2));
        if (!byte) {
            return std::nullopt;
        }
        raw[at] = *byte;
    }
    return ProgramIdentity{raw};
}

static_assert(parseProgramIdentity(kImageV5Sha256).has_value(),
              "kImageV5Sha256 must be the text of a SHA-256");

/// The identity of the program this firmware is built for.
constexpr ProgramIdentity kFirmwareProgramIdentity =
    *parseProgramIdentity(kImageV5Sha256);

}  // namespace dsp
