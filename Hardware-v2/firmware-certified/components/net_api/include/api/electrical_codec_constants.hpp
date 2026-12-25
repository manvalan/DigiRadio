// uses-cert: stamp-file GOLD 5988-C989-E935-D728
/// @file
/// Sizes and figures of the codec of GET /api/system/electrical.
#pragma once

#include <cstddef>

#include "boot/health_section_constants.hpp"
#include "core/quantity.hpp"

namespace api {

/// Samples of one page of the history: one hour.
constexpr std::size_t kHistoryPageSamples = 60;

/// Largest answer of the route. The HTTP server sets no limit of its own, so
/// the route keeps to the largest body the server bounds: the health card.
constexpr std::size_t kElectricalResponseBytes = boot::kMaxHealthBodyBytes;

/// Accuracy of VCELL, in millivolts (MAX17048 data sheet).
constexpr double kGaugeAccuracyMv = 7.5;

/// Cell voltage that accuracy is given at.
constexpr core::Voltage<core::mV> kGaugeAccuracyAt{3600};

}  // namespace api
