// uses-cert: stamp-file GOLD 8067-AC3D-A110-0F8E
/// @file
/// One-shot conversions of the ADC of the BQ25896, and VBUS_GD.
#include "power/bq25896_adc.hpp"

#include <array>

#include "power/bq25896_registers.hpp"

namespace power {

namespace {

/// Fields of REG02 a start writes. FORCE_DPDM is written 0, so that a 1
/// read during a detection is never written back and no new detection is
/// forced; ICO_EN, AUTO_DPDM_EN and the rest stay.
constexpr ChargerByte kStartFields{static_cast<std::uint8_t>(
    kConvStartBit.value() | kConvRateBit.value() |
    kForceDpdmBit.value())};

/// Bits of REG02 the read back checks: all but CONV_START, which the chip
/// clears by itself when the conversion ends (p.25).
constexpr ChargerByte kCheckedAfterStart{
    static_cast<std::uint8_t>(~kConvStartBit.value())};

}  // namespace

// uses-cert: stamp GOLD 01AE-EAC0-9326-0AE6
platform::PlatformStatus Bq25896Adc::startConversion()
{
    const auto old = io_.read(kRegAdcControl);
    if (!old.has_value()) {
        return std::unexpected(old.error());
    }
    const ChargerByte asked{static_cast<std::uint8_t>(
        (old->value() & ~kStartFields.value()) | kConvStartBit.value())};
    const platform::PlatformStatus sent = io_.write(kRegAdcControl, asked);
    if (!sent.has_value()) {
        return sent;
    }
    return io_.verify(
        FieldWrite::within(kRegAdcControl, kCheckedAfterStart, asked));
}

platform::PlatformResult<std::optional<ChargerMeasurements>>
// uses-cert: stamp GOLD 77CF-9EFD-9866-9A77
Bq25896Adc::measurements()
{
    const auto control = io_.read(kRegAdcControl);
    if (!control.has_value()) {
        return std::unexpected(control.error());
    }
    if ((control->value() & kConvStartBit.value()) != 0) {
        return std::nullopt;
    }
    const auto bytes = readAdc();
    if (!bytes.has_value()) {
        return std::unexpected(bytes.error());
    }
    return decodeMeasurements(*bytes);
}

// uses-cert: stamp GOLD 9F0B-38F0-68DD-44A8
platform::PlatformResult<VbusPresence> Bq25896Adc::vbus()
{
    const auto input = io_.read(kRegInputAdc);
    if (!input.has_value()) {
        return std::unexpected(input.error());
    }
    return (input->value() & kVbusGoodBit.value()) != 0
        ? VbusPresence::Present
        : VbusPresence::Absent;
}

// uses-cert: stamp GOLD 8DC1-84D2-9024-2B09
platform::PlatformResult<ChargerRegulation> Bq25896Adc::regulation()
{
    const auto thermal = io_.read(kRegBatteryAdc);
    if (!thermal.has_value()) {
        return std::unexpected(thermal.error());
    }
    const auto dpm = io_.read(kRegDpmStatus);
    if (!dpm.has_value()) {
        return std::unexpected(dpm.error());
    }
    return regulationOf(*thermal, *dpm);
}

// uses-cert: stamp GOLD 9D46-8E5A-25BC-9336
platform::PlatformResult<AdcBytes> Bq25896Adc::readAdc()
{
    constexpr std::array registers{
        kRegBatteryAdc, kRegSystemAdc, kRegInputAdc, kRegCurrentAdc};
    AdcBytes bytes{ChargerByte{0}, ChargerByte{0}, ChargerByte{0},
                   ChargerByte{0}};
    auto next = bytes.begin();
    for (const ChargerRegister reg : registers) {
        const auto read = io_.read(reg);
        if (!read.has_value()) {
            return std::unexpected(read.error());
        }
        *next = *read;
        ++next;
    }
    return bytes;
}

}  // namespace power
