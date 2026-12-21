// uses-cert: stamp-file GOLD 698D-EF5E-8BB3-E6FB
/// @file
/// Plan of one safeload of the ADAU1452: which cells are written, in which
/// order (data sheet Rev. D, Table 62). Pure: it touches no bus.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "dsp/dsp_constants.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp {

/// One write of a 4-byte parameter cell.
// uses-cert: stamp GOLD F704-CEED-3D3A-3401
struct CellWrite {
    /// Address of the cell or safeload register.
    std::uint16_t address;
    /// Value the cell receives.
    std::int32_t value;
};

/// The writes of one safeload, in the order they must reach the chip. Only
/// planSafeload makes one, so every plan ends with the word count.
// uses-cert: stamp GOLD 0BA4-5F20-FE63-7BA3
class SafeloadPlan {
public:
    /// The planned writes, first to last.
    [[nodiscard]] std::span<const CellWrite> writes() const;

private:
    friend std::expected<SafeloadPlan, DspError> planSafeload(
        std::uint16_t target, std::span<const std::int32_t> words);

    SafeloadPlan() = default;

    /// Appends one write.
    void add(std::uint16_t address, std::int32_t value);

    std::array<CellWrite, kSafeloadMaxWrites> cells_{};
    std::size_t size_ = 0;
};

/// Plans the safeload of 1 to kSafeloadMaxWords words to the cells starting
/// at `target`: the data slots used, the target address, then the word count,
/// which triggers the transfer. Other sizes give DspError::BadArgument.
[[nodiscard]] std::expected<SafeloadPlan, DspError> planSafeload(
    std::uint16_t target, std::span<const std::int32_t> words);

/// The bytes of a cell as sent to the chip: big-endian, two's complement.
[[nodiscard]] std::array<std::uint8_t, kCellBytes> cellBytes(
    std::int32_t value);

/// The value of a cell read from the chip; the inverse of cellBytes.
[[nodiscard]] std::int32_t cellValue(
    const std::array<std::uint8_t, kCellBytes>& bytes);

}  // namespace dsp
