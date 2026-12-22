// uses-cert: stamp-file GOLD 2576-40D0-0284-4E1E
/// @file
/// The running image as its ESP-IDF app descriptor describes it.
#pragma once

#include "boot/app_identity.hpp"

namespace composition {

/// Reads the version and the ELF SHA-256 of the running image from its app
/// descriptor, which is in flash and never changes while the image runs.
[[nodiscard]] boot::ImageIdentity readRunningImage();

}  // namespace composition
