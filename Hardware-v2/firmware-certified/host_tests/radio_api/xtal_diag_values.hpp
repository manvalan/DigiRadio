// uses-cert: stamp-file GOLD 784A-7EE6-683E-9291
/// @file
/// Values of the tests of the crystal check.
#pragma once

#include <cstddef>

#include "radio/crystal_resolver.hpp"

namespace radio_api_test {

/// Longest detail of a check.
constexpr std::size_t kMaxDetail = 47;

/// A board without records.
constexpr radio::ResolvedCrystal kFactoryCrystal{
    radio::kDefaultPowerUp, radio::CrystalOrigin::Default,
    radio::RecordState::Absent, radio::RecordState::Absent};

}  // namespace radio_api_test
