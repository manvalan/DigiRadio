// uses-cert: stamp-file GOLD 3694-BE29-8135-DFB5
/// @file
/// The progress of a job that counts its points.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"

namespace radio {

/// Share done of a number of points out of all, which is not zero.
[[nodiscard]] core::Ratio<core::percent> shareOf(std::size_t done,
                                                 std::size_t all) noexcept;

}  // namespace radio
