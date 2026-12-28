// uses-cert: stamp-file GOLD 2BC6-7E47-5FE5-9A95
/// @file
/// The limits of the bodies of the crystal job.
#pragma once

#include "core/quantity.hpp"

namespace api {

/// Most bytes of the answer to GET /api/tuner/xtal-job, the worst case of
/// the points included: the HTTP task keeps the whole answer on its heap
/// before it sends it.
constexpr core::Size<core::bytes> kCrystalJobReplyMaxBytes{2048};

}  // namespace api
