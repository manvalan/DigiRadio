// uses-cert: stamp-file GOLD F1E8-DFAF-E548-4BDA
/// @file
/// Download of the DSP program image into a chip already in SPI mode.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <span>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/program_image.hpp"
#include "dsp/register_override.hpp"

namespace dsp {

/// Writes the records of an image to the chip and nothing else: no EEPROM,
/// no self boot. Memory is read back block by block; registers are not,
/// because some clear themselves or are write-only.
// uses-cert: stamp GOLD 53F6-43C6-C8BA-FD2D
class ProgramLoader {
public:
    /// Uses the bus and the delay, which must outlive this object.
    // uses-cert: stamp GOLD E136-4D6F-78A7-7678
    ProgramLoader(IAdauBus& bus, IDspDelay& delay) noexcept
        : bus_(bus), delay_(delay) {}

    /// Downloads the image, then succeeds only if the PLL reads locked and
    /// the core reads running. The first failure ends the download.
    std::expected<void, DspError> load(const ProgramImage& image,
        std::optional<RegisterOverride> replacement);

private:
    std::expected<void, DspError> runStep(const ImageRecord& record,
        const std::optional<RegisterOverride>& replacement);
    std::expected<void, DspError> writeRecord(const ImageRecord& record,
        const std::optional<RegisterOverride>& replacement);
    std::expected<void, DspError> writeBlock(
        std::uint16_t address, std::span<const std::uint8_t> block);
    std::expected<void, DspError> verifyBlock(
        std::uint16_t address, std::span<const std::uint8_t> block);
    std::expected<void, DspError> verifyStarted();

    IAdauBus& bus_;
    IDspDelay& delay_;
};

}  // namespace dsp
