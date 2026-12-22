// uses-cert: stamp-file GOLD 2E2E-1BD7-02EF-7B9C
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
// uses-cert: stamp GOLD 21B5-DAC6-A663-319B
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
