// uses-cert: stamp-file GOLD EDB7-196C-9B9B-0C4B
/// @file
/// A bus that can lose the answer of a write the chip has taken, and a chip
/// written through it.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "dsp/adau_bus.hpp"
#include "strip_bench.hpp"

namespace dsp::test {

/// Passes everything on; one write is carried out and reported as failed.
// uses-cert: stamp GOLD ABE2-51E5-D9A4-E4F9
class LostAnswerBus : public IAdauBus {
public:
    /// Passes on to that bus, which must outlive this one.
    // uses-cert: stamp GOLD 38DE-DD82-A277-5015
    explicit LostAnswerBus(IAdauBus& chip) noexcept : chip_(chip) {}

    /// The write with this ordinal (from 1) arrives, and its answer does
    /// not.
    // uses-cert: stamp GOLD AA7C-7975-BDB4-8F7E
    void loseAnswerOfWrite(std::size_t ordinal) noexcept { lost_ = ordinal; }

    /// Writes, and fails when the answer is the lost one.
    // uses-cert: stamp GOLD F3A2-ABE6-079C-0FCD
    std::expected<void, DspError> write(
        std::uint16_t address, std::span<const std::uint8_t> data) override
    {
        const auto done = chip_.write(address, data);
        if (++writes_ == lost_) {
            return std::unexpected(DspError::Spi);
        }
        return done;
    }

    /// Reads from the chip.
    // uses-cert: stamp GOLD 2FCE-7739-0A15-615E
    std::expected<void, DspError> read(
        std::uint16_t address, std::span<std::uint8_t> out) override
    {
        return chip_.read(address, out);
    }

private:
    IAdauBus& chip_;
    std::size_t writes_ = 0;
    std::size_t lost_ = 0;
};

/// A chip whose writer goes through such a bus.
// uses-cert: stamp GOLD 9671-0617-E46F-D8E9
struct LossyChip : StripChip {
    /// Loses nothing until told.
    LostAnswerBus lossy{bus};
    /// The writer of the cells, over the lossy bus.
    SafeloadWriter through{lossy, delay};
};

}  // namespace dsp::test
