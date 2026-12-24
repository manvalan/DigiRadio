// uses-cert: stamp-file GOLD 29B9-5079-F3B6-8F5A
/// @file
/// The alternative frequencies of a station.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"
#include "radio/rds_constants.hpp"

namespace radio {

/// Up to kAfCapacity different frequencies, in the order heard.
// uses-cert: stamp GOLD 10A0-E625-B219-26B6
class AfList {
public:
    /// Adds a frequency not yet held, while there is room.
    void add(core::Frequency<core::kHz> frequency) noexcept;

    /// How many are held.
    [[nodiscard]] std::size_t size() const noexcept;

    /// The one at index, which is below size().
    [[nodiscard]] core::Frequency<core::kHz> at(
        std::size_t index) const noexcept;

    /// Same frequencies in the same order.
    [[nodiscard]] bool operator==(const AfList&) const noexcept = default;

private:
    std::array<std::int32_t, kAfCapacity> khz_{};
    std::size_t size_ = 0;
};

}  // namespace radio
