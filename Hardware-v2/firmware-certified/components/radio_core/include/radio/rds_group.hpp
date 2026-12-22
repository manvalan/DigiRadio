// uses-cert: stamp-file GOLD 2EAE-3954-9431-3CA4
/// @file
/// One RDS group with the error counts of its blocks.
#pragma once

#include <array>
#include <cstddef>
#include <span>

#include "radio/rds_constants.hpp"
#include "radio/rds_types.hpp"

namespace radio {

/// A group as the chip gives it: RESP11 to RESP19 of FM_RDS_STATUS.
// uses-cert: stamp GOLD 711F-2A2B-AD1E-F945
class RdsGroup {
public:
    /// The error byte and the eight block bytes.
    explicit RdsGroup(
        std::span<const std::byte, kRdsGroupBytes> raw) noexcept;

    /// Group type and version, from block B.
    [[nodiscard]] RdsGroupCode code() const noexcept;

    /// The bits of a block.
    [[nodiscard]] RdsWord word(RdsBlockId block) const noexcept;

    /// How much the block can be trusted.
    [[nodiscard]] BlockQuality quality(RdsBlockId block) const noexcept;

private:
    std::array<std::byte, kRdsBlockBytes> blocks_{};
    std::byte errors_{0};
};

}  // namespace radio
