// uses-cert: stamp-file GOLD DE7F-26A8-4578-A1CC
/// @file
/// Per-board option "ESP32 I2S off": what it means, how it changes the DSP
/// program and how the chip is checked for it. For boards where the ESP32
/// must not get I2S clocks, e.g. a BCLK/LRCLK solder bridge.
#pragma once

#include <expected>
#include <optional>

#include "dsp/adau_registers.hpp"
#include "dsp/board_options.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/esp_i2s_option.hpp"
#include "dsp/program_image.hpp"
#include "dsp/register_override.hpp"

namespace dsp {

/// The option the firmware acts on. A missing or unreadable option is Off,
/// the safe side: a board whose state is unknown may have shorted clock
/// lines, so no clock is driven toward the ESP32. The cost is only silence
/// on that link; a board that wants it must store the option.
[[nodiscard]] Esp32I2s resolveEspI2s(
    std::expected<Esp32I2s, DspError> stored);

/// The replacement to give the loader: the slave value when Off, nothing
/// when On, so the value of the program is kept.
[[nodiscard]] std::optional<RegisterOverride> i2sOverrideFor(
    Esp32I2s option);

/// Passes only when the image writes SERIAL_BYTE_5_0; the loader would
/// otherwise ignore the replacement silently. Else DspError::BadImage.
[[nodiscard]] std::expected<void, DspError> checkImageSetsSerialByte50(
    const ProgramImage& image);

/// After the load, passes only when SERIAL_BYTE_5_0 reads the value of the
/// option. A silent chip is Unhealthy, another value OptionMismatch.
[[nodiscard]] std::expected<void, DspError> verifyI2sApplied(
    const AdauRegisters& registers, Esp32I2s option);

/// The query IEspI2sOption answered from the stored board options.
// uses-cert: stamp GOLD E990-5E31-1E11-719F
class EspI2sOptionView : public IEspI2sOption {
public:
    /// Uses the options, which must outlive this object.
    // uses-cert: stamp GOLD 6F8E-8CD7-BC12-FD2E
    explicit EspI2sOptionView(const IBoardOptions& options) noexcept
        : options_(options) {}

    /// True only when the stored option resolves to On.
    [[nodiscard]] bool enabled() const override;

private:
    const IBoardOptions& options_;
};

}  // namespace dsp
