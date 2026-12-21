/// @file
/// Reading of the MAX17048 fuel gauge and its diagnostic verdict.
#include "power/max17048.hpp"

#include <array>

#include "platform/board_constants.hpp"
#include "platform/bus_constants.hpp"
#include "power/max17048_registers.hpp"

namespace power {

namespace {

/// Time limit of every transfer with the gauge.
constexpr platform::I2cTiming kTiming{platform::kI2cDefaultTimeoutMs};

/// Millivolts of a VCELL value, rounded down. The product needs 64 bits.
std::uint32_t cellMillivolts(std::uint16_t raw) noexcept
{
    return static_cast<std::uint32_t>(raw * kVcellStepNv / kNvPerMv);
}

}  // namespace

platform::PlatformResult<GaugeReading> Max17048::read()
{
    const auto answer = bus_.probe(platform::kAddrMax17048, kTiming);
    if (answer.has_value()) {
        return readPresent();
    }
    if (answer.error() == platform::PlatformError::Nack) {
        return GaugeReading{GaugeState::Absent, {}};
    }
    return std::unexpected(answer.error());
}

platform::PlatformResult<GaugeReading> Max17048::readPresent()
{
    const auto version = readWord(kRegVersion);
    if (!version.has_value()) {
        return std::unexpected(version.error());
    }
    if ((*version & kVersionFamilyMask) != kVersionFamily) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return readLevel();
}

platform::PlatformResult<GaugeReading> Max17048::readLevel()
{
    const auto cell = readWord(kRegVcell);
    if (!cell.has_value()) {
        return std::unexpected(cell.error());
    }
    const auto charge = readWord(kRegSoc);
    if (!charge.has_value()) {
        return std::unexpected(charge.error());
    }
    return GaugeReading{GaugeState::Present,
                        {cellMillivolts(*cell), *charge}};
}

platform::PlatformResult<std::uint16_t> Max17048::readWord(std::uint8_t reg)
{
    const std::array<std::uint8_t, 1> request{reg};
    std::array<std::uint8_t, kGaugeWordBytes> reply{};
    const auto count = bus_.writeRead(
        {platform::kAddrMax17048, request, reply, kTiming});
    if (!count.has_value()) {
        return std::unexpected(count.error());
    }
    if (*count != reply.size()) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return static_cast<std::uint16_t>(
        (reply.front() << kGaugeHighByteShift) | reply.back());
}

GaugeVerdict diagVerdict(
    const platform::PlatformResult<GaugeReading>& reading) noexcept
{
    if (!reading.has_value()) {
        const bool stranger =
            reading.error() == platform::PlatformError::Driver;
        return {Verdict::Fail,
                stranger ? GaugeReason::NotAGauge : GaugeReason::BusError};
    }
    if (reading->state == GaugeState::Absent) {
        return {Verdict::Fail, GaugeReason::Absent};
    }
    return {Verdict::Pass, GaugeReason::None};
}

}  // namespace power
