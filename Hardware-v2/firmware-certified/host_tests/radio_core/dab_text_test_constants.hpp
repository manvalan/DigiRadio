// uses-cert: stamp-file GOLD B8E5-4BAF-6480-6A42
/// @file
/// Vectors of the DAB text tests.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace radio_test {

/// The bytes of a vector.
template <typename... Byte>
// uses-cert: stamp GOLD 5FB5-D6E8-4A25-5988
constexpr std::array<std::byte, sizeof...(Byte)> bytesOf(Byte... value)
{
    return {static_cast<std::byte>(value)...};
}

}  // namespace radio_test
