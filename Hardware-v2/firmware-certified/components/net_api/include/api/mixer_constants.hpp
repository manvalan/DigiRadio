// uses-cert: stamp-file GOLD 7FB5-E0D3-3052-AA7A
/// @file
/// Limits of the bodies of the mixer. Values only: no function lives here.
#pragma once

namespace api {

/// Largest size of a level that is read, in tenths of a dB: beyond every
/// strip, and held by the type of a level. A larger one is read as this.
constexpr double kMixerReadBoundDeciDb = 10000;

}  // namespace api
