// uses-cert: stamp-file GOLD B446-1DC5-BD9B-4651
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

// uses-cert: stamp GOLD 428D-A1B7-A41D-7B80
EspI2sSetting resolveEspI2sSetting(const StoredEspI2s& stored)
{
    if (!stored) {
        return {Esp32I2s::Off, OptionOrigin::ReadError};
    }
    if (!*stored) {
        return {Esp32I2s::Off, OptionOrigin::Absent};
    }
    return {**stored, OptionOrigin::Read};
}

// uses-cert: stamp GOLD E4AD-C2CC-60D4-C537
std::string_view toText(Esp32I2s value)
{
    return value == Esp32I2s::On ? kEspI2sOnName : kEspI2sOffName;
}

// uses-cert: stamp GOLD 9379-D406-2653-9033
std::string_view toText(OptionOrigin origin)
{
    switch (origin) {
    case OptionOrigin::Read:
        return kOriginReadName;
    case OptionOrigin::Absent:
        return kOriginAbsentName;
    case OptionOrigin::ReadError:
        break;
    }
    return kOriginReadErrorName;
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

// uses-cert: stamp GOLD AF3F-4764-5866-999A
bool EspI2sOptionView::enabled() const
{
    return setting_.value == Esp32I2s::On;
}

}  // namespace dsp
