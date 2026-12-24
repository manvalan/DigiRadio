// uses-cert: stamp-file GOLD 4955-9F26-EBB9-EDD0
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
// uses-cert: stamp GOLD 120D-AB81-E868-29F1
std::uint16_t serialByte50For(Esp32I2s option)
{
    return option == Esp32I2s::On ? kSerialByte50Out1Master
                                  : kSerialByte50Out1Slave;
}

/// True when the record writes SERIAL_BYTE_5_0.
// uses-cert: stamp GOLD B0F1-4E53-732E-F938
bool setsSerialByte50(const ImageRecord& record)
{
    return record.kind == RecordKind::Write
        && registerOffset(record.address, record.data, kRegSerialByte50)
               .has_value();
}

}  // namespace

// uses-cert: stamp GOLD CFCD-3653-9A30-DCB1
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

// uses-cert: stamp GOLD 0F73-7E71-3B0E-B1D5
std::string_view toText(Esp32I2s value)
{
    return value == Esp32I2s::On ? kEspI2sOnName : kEspI2sOffName;
}

// uses-cert: stamp GOLD 08FF-C382-1885-C87A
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

// uses-cert: stamp GOLD EA61-6F82-8B8B-E962
std::optional<RegisterOverride> i2sOverrideFor(Esp32I2s option)
{
    if (option == Esp32I2s::On) {
        return std::nullopt;
    }
    return RegisterOverride{kRegSerialByte50, serialByte50For(option)};
}

// uses-cert: stamp GOLD BFFA-C162-6FD7-1BC7
std::expected<void, DspError> checkImageSetsSerialByte50(
    const ProgramImage& image)
{
    if (!std::ranges::any_of(image.records(), setsSerialByte50)) {
        return std::unexpected(DspError::BadImage);
    }
    return {};
}

// uses-cert: stamp GOLD 9AD0-DE14-C13E-8EB2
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

// uses-cert: stamp GOLD 3621-67DA-F2AC-BF57
bool EspI2sOptionView::enabled() const
{
    return setting_.value == Esp32I2s::On;
}

}  // namespace dsp
