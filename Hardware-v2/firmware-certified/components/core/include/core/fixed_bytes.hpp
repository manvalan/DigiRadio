// uses-cert: stamp-file GOLD 39E5-60F4-0C33-F272
/// @file
/// Byte sequences of a fixed length that carry a meaning.
#pragma once

#include <array>
#include <cstdint>
#include <span>

namespace core {

/// Tag::kLength bytes of the family named by Tag.
// uses-cert: stamp GOLD D78F-1993-D933-E461
template <typename Tag>
class FixedBytes {
public:
    /// Builds the value from its bytes.
    // uses-cert: stamp GOLD D5A9-242B-69AB-B3CA
    constexpr explicit FixedBytes(
        const std::array<std::uint8_t, Tag::kLength> &raw) noexcept
        : bytes_(raw)
    {
    }

    /// The bytes, read only; they live as long as this object.
    [[nodiscard]] constexpr std::span<const std::uint8_t, Tag::kLength>
    // uses-cert: stamp GOLD 9335-7F34-18A2-1862
    bytes() const noexcept
    {
        return bytes_;
    }

    /// Same bytes.
    [[nodiscard]] constexpr bool operator==(
        const FixedBytes &) const noexcept = default;

private:
    std::array<std::uint8_t, Tag::kLength> bytes_;
};

}  // namespace core
