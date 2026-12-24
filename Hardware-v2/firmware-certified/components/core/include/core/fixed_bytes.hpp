// uses-cert: stamp-file GOLD 3D6F-F399-D797-E975
/// @file
/// Byte sequences of a fixed length that carry a meaning.
#pragma once

#include <array>
#include <cstdint>
#include <span>

namespace core {

/// Tag::kLength bytes of the family named by Tag.
// uses-cert: stamp GOLD AFAB-717F-74DC-ABB0
template <typename Tag>
class FixedBytes {
public:
    /// Builds the value from its bytes.
    // uses-cert: stamp GOLD 0C72-59F4-380C-286C
    constexpr explicit FixedBytes(
        const std::array<std::uint8_t, Tag::kLength> &raw) noexcept
        : bytes_(raw)
    {
    }

    /// The bytes, read only; they live as long as this object.
    [[nodiscard]] constexpr std::span<const std::uint8_t, Tag::kLength>
    // uses-cert: stamp GOLD 1D59-F864-656C-A155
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
