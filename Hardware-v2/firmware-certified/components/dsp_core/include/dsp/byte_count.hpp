// uses-cert: stamp-file GOLD C17F-3E9A-35C0-791E
/// @file
/// A length in bytes. A type of its own until core::Size<bytes> exists.
#pragma once

#include <compare>
#include <cstddef>

namespace dsp {

/// A number of bytes.
// uses-cert: stamp GOLD 412F-7C25-601B-00F1
class ByteCount {
public:
    /// No bytes.
    constexpr ByteCount() noexcept = default;

    /// This many bytes.
    // uses-cert: stamp GOLD 01DC-CC54-EB6A-7410
    explicit constexpr ByteCount(std::size_t bytes) noexcept
        : bytes_(bytes) {}

    /// The number of bytes.
    // uses-cert: stamp GOLD F2AB-9DD3-C723-BE87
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
