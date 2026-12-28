// uses-cert: stamp-file GOLD 7EE8-100A-784C-CC9F
/// @file
/// The progress of a job that counts its points.

#include "radio/scan_share.hpp"

#include <cstdint>

#include "radio/scan_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 2D12-F647-CD1F-260A
core::Ratio<core::percent> shareOf(std::size_t done, std::size_t all) noexcept
{
    return core::Ratio<core::percent>{
        static_cast<std::int32_t>(done * kScanWholePercent / all)};
}

}  // namespace radio
