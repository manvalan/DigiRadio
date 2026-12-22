// uses-cert: stamp-file GOLD 203F-F76C-8C4D-FD0C
/// @file
/// The order in which the names of the listed stations are read.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "radio/scan_ports.hpp"

namespace radio {

/// Places of the FM list, strongest first.
// uses-cert: stamp GOLD 1418-3B6A-7AC1-BB09
class NameOrder {
public:
    /// Reads the list and orders its places.
    void plan(const IScanSource& source);

    /// Stops after this many places.
    void limit(std::size_t most) noexcept;

    /// The next place, empty after the last.
    [[nodiscard]] std::optional<std::size_t> next() const noexcept;

    /// Leaves the next place behind.
    void advance() noexcept;

    /// Places left behind.
    [[nodiscard]] std::size_t visited() const noexcept;

    /// Places to visit in all.
    [[nodiscard]] std::size_t size() const noexcept;

private:
    std::array<std::uint8_t, kScanFmCapacity> places_{};
    std::array<std::int8_t, kScanFmCapacity> strength_{};
    std::size_t size_ = 0;
    std::size_t visited_ = 0;
};

}  // namespace radio
