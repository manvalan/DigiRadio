// uses-cert: stamp-file GOLD 3859-871B-3B6D-7CBB
/// @file
/// Scales of the ADC results of the BQ25896.
#include "power/charger_measurements.hpp"

namespace power {

namespace {

/// The value of a result register, without the flag of bit 7.
// uses-cert: stamp GOLD 258C-764A-491A-412B
std::int32_t codeOf(ChargerByte byte) noexcept
{
    return byte.value() & kAdcCodeMask.value();
}

}  // namespace

// uses-cert: stamp GOLD 1352-EFBA-BEFC-8612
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
