// uses-cert: stamp-file GOLD 3815-E322-9CDD-5D30
/// @file
/// Numbers of seek and scan. Nothing else in the scan code holds one.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"
#include "radio/dab_constants.hpp"

namespace radio {

/// Most bytes of a station name (svc::StationName of the saved stations).
constexpr std::size_t kStationTextBytes = 48;

/// Capacities of the lists of one scan.
constexpr std::size_t kScanFmCapacity = 64;
constexpr std::size_t kScanDabCapacity = 256;
constexpr std::size_t kScanPointCapacity = 206;

/// Most memory the published scan data may take (in PSRAM).
constexpr std::size_t kScanMemoryLimit = 64U * 1024U;

/// Ends of the count of entries or channels a search may examine.
constexpr std::uint8_t kScanLimitMin = 1;
constexpr std::uint8_t kScanLimitMax = 255;

/// The defaults of that count, as the legacy firmware.
constexpr std::uint8_t kScanDefaultFmSteps = 45;
constexpr std::uint8_t kScanDefaultDabSteps = 38;

/// Lowest quality of the fast information channel of a DAB ensemble.
constexpr std::int32_t kScanMinFicPercent = 35;

/// Entries closer than this with no other PI are one station.
constexpr core::Frequency<core::kHz> kSameStationSpan{100};

/// Step of the FM spectrum.
constexpr core::Frequency<core::kHz> kSpectrumFmStep{100};

/// Share of the progress of a named scan that the collection of the
/// stations takes; the names take the rest.
constexpr std::int32_t kScanCollectPercent = 60;
constexpr std::int32_t kScanWholePercent = 100;

/// Without RDS synchronism a station is left after this long; with it, its
/// name is waited for this long.
constexpr core::Delay<core::ms> kNameSyncWait{1000};
constexpr core::Delay<core::ms> kNameWait{4000};

/// Longest wait for the service list of an ensemble.
constexpr core::Delay<core::ms> kServiceListWait{4000};

/// Pause between two looks at something the chip is working on.
constexpr core::Delay<core::ms> kScanPollPeriod{50};

/// Channels the chip may refuse one after the other before a scan gives
/// up: a refused channel is skipped, this many in a row end the scan.
constexpr std::size_t kScanFailuresInARow = 3;

}  // namespace radio
