// uses-cert: stamp-file GOLD 8DBC-DE7E-D708-5420
/// @file
/// The characters a block carries.
#pragma once

#include <array>
#include <cstddef>

#include "radio/rds_types.hpp"

namespace radio {

/// The two characters of a block, the high byte first.
[[nodiscard]] std::array<std::byte, 2> charactersOf(RdsWord word) noexcept;

}  // namespace radio
