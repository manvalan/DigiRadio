// uses-cert: stamp-file GOLD 9958-88CD-2494-4E22
/// @file
/// Sizes and figures of the codec of GET /api/system/electrical.
#pragma once

#include <cstddef>

#include "core/quantity.hpp"

namespace api {

/// Samples of one page of the history: one hour.
constexpr std::size_t kHistoryPageSamples = 60;

/// Largest answer of the route. The HTTP server sets no limit of its own, so
/// the route states one: the longest health card when the route was built.
/// It is a number of its own, so that a section added to that card does not
/// let this answer grow.
constexpr std::size_t kElectricalResponseBytes = 7920;

/// Accuracy of VCELL, in millivolts (MAX17048 data sheet).
constexpr double kGaugeAccuracyMv = 7.5;

/// Cell voltage that accuracy is given at.
constexpr core::Voltage<core::mV> kGaugeAccuracyAt{3600};

}  // namespace api
