// uses-cert: stamp-file GOLD 31FD-C90D-E5C5-1C7D
/// @file
/// Whether a transfer stays inside the memory and register zones.
#pragma once

#include <cstddef>
#include <cstdint>

namespace dsp {

/// True when `size` bytes from `address`, in whole words, stay inside one
/// zone of kImageZones.
[[nodiscard]] bool insideImageZone(std::uint16_t address, std::size_t size);

}  // namespace dsp
