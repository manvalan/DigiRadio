// uses-cert: stamp-file GOLD FB00-DFFF-956E-16E4
/// @file
/// Values of the scan through ESP-IDF.
#pragma once

#include <cstdint>

namespace setup_ap_shell {

/// Most records read from one scan. It holds more nodes than the list of
/// the page, because a network is often heard from several of them.
constexpr std::uint16_t kScanMaxRecords = 64;

}  // namespace setup_ap_shell
