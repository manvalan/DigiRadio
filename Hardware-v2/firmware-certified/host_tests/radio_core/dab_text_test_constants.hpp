// uses-cert: stamp-file GOLD AC88-E636-D1F1-B303
/// @file
/// Vectors of the DAB text tests.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace radio_test {

/// The bytes of a vector.
template <typename... Byte>
// uses-cert: stamp GOLD CCA4-2BDE-79B2-4449
constexpr std::array<std::byte, sizeof...(Byte)> bytesOf(Byte... value)
{
    return {static_cast<std::byte>(value)...};
}

}  // namespace radio_test
