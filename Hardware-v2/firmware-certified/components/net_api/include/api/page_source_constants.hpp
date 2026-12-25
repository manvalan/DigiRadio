// uses-cert: stamp-file GOLD A73B-5943-09F2-8C44
/// @file
/// Sizes of what the version says about the page.
#pragma once

#include <cstddef>

namespace api {

/// Hex digits of the tag of a page: its CRC-32.
constexpr std::size_t kPageTagChars = 8;

}  // namespace api
