// uses-cert: stamp-file GOLD 708F-BE54-3AAF-68E8
/// @file
/// Download of the DSP program image into a chip already in SPI mode.
#pragma once

#include <cstdint>
#include <expected>
#include <span>

#include "dsp/adau_bus.hpp"
#include "dsp/chip_words.hpp"
#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/image_patch.hpp"
#include "dsp/program_image.hpp"

namespace dsp {

/// Writes the records of an image to the chip and nothing else: no EEPROM,
/// no self boot. Memory is read back block by block; registers are not,
/// because some clear themselves or are write-only.
// uses-cert: stamp GOLD ECBF-6CB9-A936-A8DB
class ProgramLoader {
public:
    /// Uses the bus and the delay, which must outlive this object.
    // uses-cert: stamp GOLD E136-4D6F-78A7-7678
    ProgramLoader(IAdauBus& bus, IDspDelay& delay) noexcept
        : bus_(bus), delay_(delay) {}

    /// Downloads the image, then succeeds only if the PLL reads locked and
    /// the core reads running. The first failure ends the download.
    std::expected<void, DspError> load(
        const ProgramImage& image, const ImagePatch& patch);

    /// The words the last download read to judge the start; empty before
    /// that read, and again as soon as the next download begins.
    // uses-cert: stamp GOLD A17F-DA96-C97E-8346
    [[nodiscard]] ChipWords startWords() const { return startWords_; }

private:
    std::expected<void, DspError> runStep(const ImageRecord& record,
        const ImagePatch& patch);
    void settle(std::uint16_t address);
    std::expected<void, DspError> writeRecord(const ImageRecord& record,
        const ImagePatch& patch);
    std::expected<void, DspError> writeBlock(
        std::uint16_t address, std::span<const std::uint8_t> block);
    std::expected<void, DspError> verifyBlock(
        std::uint16_t address, std::span<const std::uint8_t> block);
    std::expected<void, DspError> verifyStarted();

    IAdauBus& bus_;
    IDspDelay& delay_;
    ChipWords startWords_{};
};

}  // namespace dsp
