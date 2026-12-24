// uses-cert: stamp-file GOLD CD21-1D90-921F-C3AF
/// @file
/// Scales of the ADC results of the BQ25896.
#include "power/charger_measurements.hpp"

namespace power {

namespace {

/// The value of a result register, without the flag of bit 7.
// uses-cert: stamp GOLD BF27-4BC4-E835-71C7
std::int32_t codeOf(ChargerByte byte) noexcept
{
    return byte.value() & kAdcCodeMask.value();
}

}  // namespace

// uses-cert: stamp GOLD 3D20-C298-5C5B-C51C
ChargerMeasurements decodeMeasurements(const AdcBytes& bytes) noexcept
{
    const auto& [battery, system, input, current] = bytes;
    return {
        .battery = kAdcVoltageBase + kAdcVoltageStep * codeOf(battery),
        .system = kAdcVoltageBase + kAdcVoltageStep * codeOf(system),
        .input = kAdcInputBase + kAdcInputStep * codeOf(input),
        .charge = kAdcCurrentStep * codeOf(current)};
}

}  // namespace power
