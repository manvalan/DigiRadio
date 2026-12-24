// uses-cert: stamp-file GOLD 205C-0D30-4F36-827E
/// @file
/// Places inside the image store, typed so that they cannot be swapped.
#pragma once

#include "core/point.hpp"

namespace radio {

/// Origin of the offsets that count from the start of the image store.
// uses-cert: stamp GOLD FCE2-35AC-54FD-791D
struct StoreOrigin {};

/// Origin of the offsets that count from the start of one image.
// uses-cert: stamp GOLD 5838-4668-72B9-D0C1
struct ImageOrigin {};

/// A position in the image store.
using StoreOffset = core::Point<core::bytes, StoreOrigin>;

/// A position in one image.
using ImageOffset = core::Point<core::bytes, ImageOrigin>;

}  // namespace radio
