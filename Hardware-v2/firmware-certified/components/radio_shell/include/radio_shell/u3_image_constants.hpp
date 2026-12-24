// uses-cert: stamp-file GOLD 4B45-7F0A-51A4-EE78
/// @file
/// The image file of the Si4684 on U3. This file holds values only.
#pragma once

#include <cstddef>

namespace radio_shell {

/// Name of the file that holds the layout of the internal image store.
constexpr char kU3ImageFileName[] = "si4684.img";

/// Bytes copied at a time from the internal store to the file, on the
/// stack of the fs task.
constexpr std::size_t kMirrorBlockBytes = 512;

}  // namespace radio_shell
