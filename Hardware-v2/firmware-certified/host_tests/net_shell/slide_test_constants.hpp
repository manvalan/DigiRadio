// uses-cert: stamp-file GOLD 3A2B-F148-9ECE-41F5
/// @file
/// Numbers of the slide tests.
#pragma once

#include <cstddef>

#include "net_shell/stream_constants.hpp"

namespace net_shell_test {

/// Bytes of one block, and of the part past the whole blocks of a slide.
constexpr std::size_t kBlock = net_shell::kSlideChunkBytes.value();
constexpr std::size_t kSlideTail = 512;

}  // namespace net_shell_test
