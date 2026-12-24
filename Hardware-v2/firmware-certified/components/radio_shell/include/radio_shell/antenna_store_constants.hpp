// uses-cert: stamp-file GOLD BC25-8C55-637D-0591
/// @file
/// Where the antenna capacitors live in NVS, and their layout.
#pragma once

#include <cstddef>
#include <cstdint>

namespace radio_shell {

/// Keys of the records in the namespace of the radio, one for each band.
constexpr char kAntennaFmKey[] = "ant_fm";
constexpr char kAntennaDabKey[] = "ant_dab";

/// Version and step of the capacitor.
constexpr std::uint8_t kAntennaRecordVersion = 1;
constexpr std::size_t kAntennaVersionAt = 0;
constexpr std::size_t kAntennaStepAt = 1;
constexpr std::size_t kAntennaRecordBytes = kAntennaStepAt + 1;

}  // namespace radio_shell
