// uses-cert: stamp-file GOLD 5857-8857-7867-917F
/// @file
/// Numbers of the net_shell tests.
#pragma once

#include <array>
#include <cstddef>

#include "api/route_paths.hpp"

namespace net_shell_test {

/// Position of the play endpoint among the fakes.
constexpr std::size_t kPlayFake = 3;

/// Position of the seek endpoint among the fakes.
constexpr std::size_t kSeekFake = 4;

/// Position of the audio profile endpoint among the fakes.
constexpr std::size_t kProfileFake = 5;

/// The fake that each row of the route table must reach; the audio profile
/// serves its GET and its PUT rows.
constexpr std::array<std::size_t, api::kApiRouteCount> kFakeOfRow{
    0, 1, 2, 3, 4, 5, 5};

}  // namespace net_shell_test
