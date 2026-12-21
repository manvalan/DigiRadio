// uses-cert: stamp-file GOLD 4E96-B1DE-AC5C-0A52
/// @file
/// Per-board option "ESP32 I2S off": what it means, how it changes the DSP
/// program and how the chip is checked for it. For boards where the ESP32
/// must not get I2S clocks, e.g. a BCLK/LRCLK solder bridge.
#pragma once

#include <expected>
#include <optional>
#include <string_view>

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
[[nodiscard]] EspI2sSetting resolveEspI2sSetting(const StoredEspI2s& stored);

/// Name of the value in health and diag: "on" or "off".
[[nodiscard]] std::string_view toText(Esp32I2s value);

/// Name of the origin in health and diag.
[[nodiscard]] std::string_view toText(OptionOrigin origin);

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
// uses-cert: stamp GOLD 3B9F-559D-DC41-996F
class EspI2sOptionView : public IEspI2sOption {
public:
    /// Reads the option here, once: the DSP is loaded once per boot, so
    /// this object keeps reporting the value given to that load. The
    /// options are not used after construction.
    // uses-cert: stamp GOLD 1117-EBD5-17F6-A469
    explicit EspI2sOptionView(const IBoardOptions& options)
        : setting_(resolveEspI2sSetting(options.espI2s())) {}

    /// The value in use and where it came from.
    // uses-cert: stamp GOLD 404E-C182-32DC-247C
    [[nodiscard]] EspI2sSetting setting() const noexcept { return setting_; }

    /// True only when the option resolves to On.
    [[nodiscard]] bool enabled() const override;

private:
    const EspI2sSetting setting_;
};

}  // namespace dsp
