// uses-cert: stamp-file GOLD 6EF0-90E2-61B4-6BAA
/// @file
/// Fake flash of the image store tests: the legacy header followed by three
/// synthetic images, all in RAM.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "image_test_constants.hpp"
#include "radio/flash_reader.hpp"

namespace radio_test {

/// Flash region in RAM. A region cut short gives short reads, as a failing
/// flash would.
// uses-cert: stamp GOLD 63BF-4504-8284-3F05
class FakeFlashReader : public radio::IFlashReader {
public:
    /// A store as the legacy firmware left it.
    // uses-cert: stamp GOLD 47C0-F430-EA6B-2E08
    FakeFlashReader() : bytes_(kFakeStoreBytes)
    {
        std::ranges::copy(kLegacyHeader, bytes_.begin());
        for (std::size_t i = 0; i < kImageSizes.size(); ++i) {
            writeImage(i);
        }
    }

    // uses-cert: stamp GOLD 2ED8-618B-9C6D-4CE1
    [[nodiscard]] radio::RadioResult<std::size_t> read(
        radio::StoreOffset offset,
        std::span<std::uint8_t> out) const override
    {
        const std::size_t from = std::min(
            static_cast<std::size_t>(offset.fromOrigin().value()),
            bytes_.size());
        const std::size_t count = std::min(out.size(), bytes_.size() - from);
        std::ranges::copy(std::span(bytes_).subspan(from, count),
                          out.begin());
        return count;
    }

    /// Writes another header over the store.
    // uses-cert: stamp GOLD B85F-BAC6-0149-48F6
    void setHeader(std::span<const std::uint8_t> header)
    {
        std::ranges::copy(header, bytes_.begin());
    }

    /// Changes one byte of the region.
    // uses-cert: stamp GOLD 4069-5AA7-B32D-7F8C
    void flip(std::size_t offset) { bytes_.at(offset) ^= 1; }

    /// Leaves the region as an erased flash: every bit set.
    // uses-cert: stamp GOLD 9B27-6CDB-78E6-5356
    void erase() { std::ranges::fill(bytes_, kErasedByte); }

    /// Drops every byte from an offset on.
    // uses-cert: stamp GOLD A552-215E-2A5E-9E52
    void cutAt(std::size_t offset) { bytes_.resize(offset); }

private:
    // uses-cert: stamp GOLD 8A73-A47A-36DF-425F
    void writeImage(std::size_t image)
    {
        for (std::size_t k = 0; k < kImageSizes[image]; ++k) {
            bytes_[kImageOffsets[image] + k] =
                static_cast<std::uint8_t>(k * kPatternStep + image);
        }
    }

    std::vector<std::uint8_t> bytes_;
};

}  // namespace radio_test
