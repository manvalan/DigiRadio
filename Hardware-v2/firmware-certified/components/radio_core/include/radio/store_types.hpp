// uses-cert: stamp-file GOLD 6DA6-CF7D-FF48-C700
/// @file
/// Places inside the image store, typed so that they cannot be swapped.
#pragma once

#include "core/point.hpp"

namespace radio {

/// Origin of the offsets that count from the start of the image store.
// uses-cert: stamp GOLD 4CE5-8BB0-A977-197A
struct StoreOrigin {};

/// Origin of the offsets that count from the start of one image.
// uses-cert: stamp GOLD 831B-5035-37AA-930D
struct ImageOrigin {};

/// A position in the image store.
using StoreOffset = core::Point<core::bytes, StoreOrigin>;

/// A position in one image.
using ImageOffset = core::Point<core::bytes, ImageOrigin>;

}  // namespace radio
