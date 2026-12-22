// uses-cert: stamp-file GOLD 8F06-9435-23A6-749F
/// @file
/// Register transfers of the MAX17048.
#include "power/max17048_register_io.hpp"

#include <array>
#include <cstdint>

#include "platform/board_constants.hpp"
#include "platform/bus_constants.hpp"
#include "platform/byte_count.hpp"

namespace power {

namespace {

/// Time limit of every transfer with the gauge.
constexpr platform::I2cTimeout kTimeout = platform::kI2cDefaultTimeout;

}  // namespace

// uses-cert: stamp GOLD 680D-E2C4-2109-0CEA
platform::PlatformStatus Max17048RegisterIo::probe()
{
    return bus_.probe(platform::kAddrMax17048, kTimeout);
}

// uses-cert: stamp GOLD 79B0-3573-15E6-7F0E
platform::PlatformResult<GaugeWord> Max17048RegisterIo::read(
    GaugeRegister reg)
{
    const std::array<std::uint8_t, 1> request{reg.value()};
    std::array<std::uint8_t, kGaugeWordBytes> reply{};
    const auto count = bus_.writeRead(
        {platform::kAddrMax17048, request, reply, kTimeout});
    if (!count.has_value()) {
        return std::unexpected(count.error());
    }
    if (*count != platform::byteCount(reply.size())) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return GaugeWord{static_cast<std::uint16_t>(
        (reply.front() << kGaugeHighByteShift) | reply.back())};
}

}  // namespace power
