// uses-cert: stamp-file GOLD 06C9-3D8B-7D93-E244
/// @file
/// Reading a SHA-256 digest from its text.

#include "recovery/digest_hex.hpp"

#include <array>
#include <cstdint>

#include "recovery/recovery_constants.hpp"

namespace recovery {

namespace {

/// The byte written by two lowercase hexadecimal digits.
// uses-cert: stamp GOLD 106C-ABF7-E69E-AEA8
std::optional<std::uint8_t> byteValue(std::string_view pair)
{
    const std::size_t high = kHexDigits.find(pair.front());
    const std::size_t low = kHexDigits.find(pair.back());
    if (high == std::string_view::npos || low == std::string_view::npos) {
        return std::nullopt;
    }
    return static_cast<std::uint8_t>((high * kHexDigits.size()) + low);
}

}  // namespace

// uses-cert: stamp GOLD F3B4-5BFD-2C68-BDAA
std::optional<core::Sha256Digest> digestFromHex(std::string_view text)
{
    std::array<std::uint8_t, core::Sha256Tag::kLength> raw{};
    if (text.size() != raw.size() * kDigitsPerByte) {
        return std::nullopt;
    }
    for (std::size_t index = 0; index < raw.size(); ++index) {
        const auto byte = byteValue(
            text.substr(index * kDigitsPerByte, kDigitsPerByte));
        if (!byte) {
            return std::nullopt;
        }
        raw[index] = *byte;
    }
    return core::Sha256Digest{raw};
}

}  // namespace recovery
