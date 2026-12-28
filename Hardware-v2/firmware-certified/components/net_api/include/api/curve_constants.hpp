// uses-cert: stamp-file GOLD AA3F-8208-87A8-BDA0
/// @file
/// The limits of the bodies of the antenna curve.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"

namespace api {

/// Most channels a curve measures.
constexpr std::size_t kMaxCurveChannels = 6;

/// Most bytes of the answer to GET /api/tuner/antenna-curve, the worst
/// case of the points included: the HTTP task keeps the whole answer on
/// its heap before it sends it.
constexpr core::Size<core::bytes> kCurveReplyMaxBytes{10240};

}  // namespace api
