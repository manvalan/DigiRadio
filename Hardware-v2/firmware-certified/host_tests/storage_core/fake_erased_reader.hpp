// uses-cert: stamp-file GOLD 290A-BDAD-9E52-70FF
/// @file
/// A blank flash of which a test may write single bytes or break the reads.
#pragma once

#include <algorithm>
#include <cstdint>
#include <set>
#include <vector>

#include "storage/block_reader.hpp"
#include "storage/fs_blank_constants.hpp"

namespace storage_test {

/// Reads of an erased flash, logged by offset.
// uses-cert: stamp GOLD A1D6-93F7-D21E-2F3C
class FakeErasedReader final : public storage::IBlockReader {
public:
    // uses-cert: stamp GOLD 4948-2A2F-EF68-652D
    [[nodiscard]] platform::PlatformResult<std::size_t> read(
        std::uint32_t offset, std::span<std::uint8_t> buffer) override
    {
        offsets.push_back(offset);
        if (!result) {
            return std::unexpected{result.error()};
        }
        std::ranges::fill(buffer, storage::kErasedByte);
        for (const std::uint32_t at : written) {
            if (at >= offset && at - offset < buffer.size()) {
                buffer[at - offset] = 0;
            }
        }
        return buffer.size() - missing;
    }

    /// Offsets of the bytes that are not erased.
    std::set<std::uint32_t> written;
    /// Offsets read, in order.
    std::vector<std::uint32_t> offsets;
    /// What the reads answer.
    platform::PlatformStatus result{};
    /// Bytes that each read comes short of.
    std::size_t missing{0};
};

}  // namespace storage_test
