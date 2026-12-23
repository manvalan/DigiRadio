// uses-cert: stamp-file GOLD 4E90-B098-D73B-B9CE
/// @file
/// One-shot conversions of the ADC of the BQ25896, and VBUS_GD.
#include "power/bq25896_adc.hpp"

#include <array>

#include "power/bq25896_registers.hpp"

namespace power {

namespace {

/// One single conversion asked, the continuous one off. FORCE_DPDM is
/// written 0, so that a 1 read during a detection is never written back
/// and no new detection is forced; ICO_EN, AUTO_DPDM_EN and the rest stay.
constexpr FieldWrite kSingleConversion = FieldWrite::within(
    kRegAdcControl,
    ChargerByte{static_cast<std::uint8_t>(kConvStartBit.value() |
                                          kConvRateBit.value() |
                                          kForceDpdmBit.value())},
    kConvStartBit);

}  // namespace

// uses-cert: stamp GOLD 0DBC-85B7-2968-DAFB
platform::PlatformStatus Bq25896Adc::startConversion()
{
    return io_.update(kSingleConversion);
}

platform::PlatformResult<std::optional<ChargerMeasurements>>
// uses-cert: stamp GOLD E2E3-781B-CCBE-BE35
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

// uses-cert: stamp GOLD B826-2EA8-5024-FEC5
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

// uses-cert: stamp GOLD 2FEF-D1B1-653D-D4E9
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
