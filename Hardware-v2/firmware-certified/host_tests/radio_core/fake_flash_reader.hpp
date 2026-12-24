// uses-cert: stamp-file GOLD 10CF-F8F6-F50A-E518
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
// uses-cert: stamp GOLD 16C4-450E-FE64-4481
class FakeFlashReader : public radio::IFlashReader {
public:
    /// A store as the legacy firmware left it.
    // uses-cert: stamp GOLD 71F0-692D-1B27-43F1
    FakeFlashReader() : bytes_(kFakeStoreBytes)
    {
        std::ranges::copy(kLegacyHeader, bytes_.begin());
        for (std::size_t i = 0; i < kImageSizes.size(); ++i) {
            writeImage(i);
        }
    }

    // uses-cert: stamp GOLD D292-9D37-473A-8A4C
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
    // uses-cert: stamp GOLD A3BC-F84B-8550-F5AA
    void setHeader(std::span<const std::uint8_t> header)
    {
        std::ranges::copy(header, bytes_.begin());
    }

    /// Changes one byte of the region.
    // uses-cert: stamp GOLD 879D-752E-0F5E-AC43
    void flip(std::size_t offset) { bytes_.at(offset) ^= 1; }

    /// Leaves the region as an erased flash: every bit set.
    // uses-cert: stamp GOLD C999-9E7A-543E-123C
    void erase() { std::ranges::fill(bytes_, kErasedByte); }

    /// Drops every byte from an offset on.
    // uses-cert: stamp GOLD DAAE-2BC0-74EA-F4A7
    void cutAt(std::size_t offset) { bytes_.resize(offset); }

private:
    // uses-cert: stamp GOLD E5DF-6B10-E657-6D93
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
