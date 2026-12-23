// uses-cert: stamp-file GOLD 51D2-5D96-E729-18D5
/// @file
/// Values of the scan through ESP-IDF.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace setup_ap_shell {

/// Most records read from one scan. It holds more nodes than the list of
/// the page, because a network is often heard from several of them.
constexpr std::uint16_t kScanMaxRecords = 64;

/// Wait between two looks at a running scan.
constexpr core::Delay<core::ms> kScanPollStep{50};

}  // namespace setup_ap_shell
