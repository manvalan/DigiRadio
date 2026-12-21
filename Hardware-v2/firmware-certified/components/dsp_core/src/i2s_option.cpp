// uses-cert: stamp-file GOLD 7D7E-643D-CE73-C58A
/// @file
/// Per-board option "ESP32 I2S off".

#include "dsp/i2s_option.hpp"

#include <algorithm>

#include "dsp/board_option_constants.hpp"
#include "dsp/dsp_constants.hpp"
#include "dsp/healthy_read.hpp"
#include "dsp/register_span.hpp"

namespace dsp {

namespace {

/// The value SERIAL_BYTE_5_0 must hold for the option.
// uses-cert: stamp GOLD 08EB-D5B1-2B94-B4FB
std::uint16_t serialByte50For(Esp32I2s option)
{
    return option == Esp32I2s::On ? kSerialByte50Out1Master
                                  : kSerialByte50Out1Slave;
}

/// True when the record writes SERIAL_BYTE_5_0.
// uses-cert: stamp GOLD 4DCA-0C1D-8DF5-04D1
bool setsSerialByte50(const ImageRecord& record)
{
    return record.kind == RecordKind::Write
        && registerOffset(record.address, record.data, kRegSerialByte50)
               .has_value();
}

}  // namespace

// uses-cert: stamp GOLD BCDF-4CD9-A77F-0138
Esp32I2s resolveEspI2s(std::expected<Esp32I2s, DspError> stored)
{
    return stored.value_or(Esp32I2s::Off);
}

// uses-cert: stamp GOLD AB51-71F8-22B1-36CA
std::optional<RegisterOverride> i2sOverrideFor(Esp32I2s option)
{
    if (option == Esp32I2s::On) {
        return std::nullopt;
    }
    return RegisterOverride{kRegSerialByte50, serialByte50For(option)};
}

// uses-cert: stamp GOLD 8D52-B7DE-DECE-2EFD
std::expected<void, DspError> checkImageSetsSerialByte50(
    const ProgramImage& image)
{
    if (!std::ranges::any_of(image.records(), setsSerialByte50)) {
        return std::unexpected(DspError::BadImage);
    }
    return {};
}

// uses-cert: stamp GOLD 33DD-91A1-241B-285E
std::expected<void, DspError> verifyI2sApplied(
    const AdauRegisters& registers, Esp32I2s option)
{
    const RegisterRead read =
        healthyRead(registers.read16(kRegSerialByte50));
    if (!read) {
        return std::unexpected(read.error());
    }
    if (*read != serialByte50For(option)) {
        return std::unexpected(DspError::OptionMismatch);
    }
    return {};
}

// uses-cert: stamp GOLD 274C-FC17-202A-B83F
bool EspI2sOptionView::enabled() const
{
    return resolveEspI2s(options_.espI2s()) == Esp32I2s::On;
}

}  // namespace dsp
