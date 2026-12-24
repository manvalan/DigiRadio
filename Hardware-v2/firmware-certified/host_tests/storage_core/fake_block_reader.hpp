// uses-cert: stamp-file GOLD A58B-220F-9DB6-60E1
/// @file
/// A block reader that serves a vector and can be told to misbehave.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <utility>
#include <vector>

#include "storage/block_reader.hpp"

namespace storage_test {

/// Serves the bytes of a vector. A read that reaches the failing offset
/// fails; a read that reaches the short offset stops there.
// uses-cert: stamp GOLD BDBA-986A-EFC5-9C65
class FakeBlockReader final : public storage::IBlockReader {
public:
    /// Serves these bytes.
    // uses-cert: stamp GOLD DF47-2832-FACF-D3AC
    explicit FakeBlockReader(std::vector<std::uint8_t> data)
        : data_{std::move(data)}
    {
    }

    /// Makes every read that covers the offset fail.
    // uses-cert: stamp GOLD B22F-53A1-54C7-50E1
    void failAt(std::uint32_t offset) noexcept { failAt_ = offset; }

    /// Makes every read stop before the offset.
    // uses-cert: stamp GOLD B828-D907-12EF-3A4F
    void cutAt(std::uint32_t offset) noexcept { cutAt_ = offset; }

    /// Copies what it has from the offset on.
    // uses-cert: stamp GOLD 68EE-8D04-607F-76E5
    [[nodiscard]] platform::PlatformResult<std::size_t> read(
        std::uint32_t offset, std::span<std::uint8_t> buffer) override
    {
        const std::size_t end = offset + buffer.size();
        if (failAt_ >= offset && failAt_ < end) {
            return std::unexpected{platform::PlatformError::Timeout};
        }
        return copyUpTo(offset, buffer);
    }

private:
    /// Copies up to the buffer size, the data end or the cut.
    // uses-cert: stamp GOLD CD11-DB3D-AE5E-A09A
    std::size_t copyUpTo(std::size_t offset,
                         std::span<std::uint8_t> buffer) const
    {
        const std::size_t limit = std::min(data_.size(), cutAt_);
        const std::size_t available = limit - std::min(offset, limit);
        const std::size_t count = std::min(available, buffer.size());
        std::ranges::copy(std::span{data_}.subspan(limit - available, count),
                          buffer.begin());
        return count;
    }

    std::vector<std::uint8_t> data_;
    std::size_t failAt_{std::numeric_limits<std::size_t>::max()};
    std::size_t cutAt_{std::numeric_limits<std::size_t>::max()};
};

}  // namespace storage_test
