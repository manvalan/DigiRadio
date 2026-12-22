// uses-cert: stamp-file GOLD 3135-6971-BE89-8F13
/// @file
/// A length in bytes. A type of its own until core::Size<bytes> exists.
#pragma once

#include <compare>
#include <cstddef>

namespace dsp {

/// A number of bytes.
// uses-cert: stamp GOLD FDC3-5104-6951-90B4
class ByteCount {
public:
    /// No bytes.
    constexpr ByteCount() noexcept = default;

    /// This many bytes.
    // uses-cert: stamp GOLD CF00-81C5-11B4-2C73
    explicit constexpr ByteCount(std::size_t bytes) noexcept
        : bytes_(bytes) {}

    /// The number of bytes.
    // uses-cert: stamp GOLD 52EE-10AE-A5C3-ECB3
    [[nodiscard]] constexpr std::size_t value() const noexcept
    {
        return bytes_;
    }

    /// Order by size.
    constexpr auto operator<=>(const ByteCount&) const noexcept = default;

private:
    std::size_t bytes_ = 0;
};

}  // namespace dsp
