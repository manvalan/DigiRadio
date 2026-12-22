// uses-cert: stamp-file GOLD 476A-97EC-9CDA-C219
/// @file
/// Register transfers of the BQ25896.
#include "power/bq25896_io.hpp"

#include <array>
#include <cstdint>

#include "platform/board_constants.hpp"
#include "platform/bus_constants.hpp"
#include "platform/byte_count.hpp"

namespace power {

namespace {

/// Time limit of every transfer with the charger.
constexpr platform::I2cTimeout kTimeout = platform::kI2cDefaultTimeout;

}  // namespace

// uses-cert: stamp GOLD E99A-0F14-EFC6-B0D6
platform::PlatformResult<ChargerByte> Bq25896Io::read(ChargerRegister reg)
{
    const std::array<std::uint8_t, 1> request{reg.value()};
    std::array<std::uint8_t, 1> reply{};
    const auto count = bus_.writeRead(
        {platform::kAddrBq25896, request, reply, kTimeout});
    if (!count.has_value()) {
        return std::unexpected(count.error());
    }
    if (*count != platform::byteCount(reply.size())) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return ChargerByte{reply.front()};
}

// uses-cert: stamp GOLD 443B-E3DF-F6C7-B439
platform::PlatformStatus Bq25896Io::confirmIdentity()
{
    if (!part_.has_value()) {
        const auto info = read(kRegPartInfo);
        if (!info.has_value()) {
            return std::unexpected(info.error());
        }
        part_ = static_cast<PartNumber>(
            (info->value() & kPartNumberMask.value()) >> kPartNumberShift);
    }
    if (*part_ != PartNumber::Bq25896) {
        return std::unexpected(platform::PlatformError::WrongDevice);
    }
    return {};
}

// uses-cert: stamp GOLD B9A5-7168-F86A-32F9
platform::PlatformStatus Bq25896Io::write(
    ChargerRegister reg, ChargerByte value)
{
    const platform::PlatformStatus known = confirmIdentity();
    if (!known.has_value()) {
        return known;
    }
    const std::array<std::uint8_t, 2> data{reg.value(), value.value()};
    return bus_.write(platform::kAddrBq25896, data, kTimeout);
}

// uses-cert: stamp GOLD 0B0B-02A1-BCF4-BE83
platform::PlatformStatus Bq25896Io::update(const FieldWrite& field)
{
    const auto old = read(field.reg());
    if (!old.has_value()) {
        return std::unexpected(old.error());
    }
    const auto changed = static_cast<std::uint8_t>(
        (old->value() & ~field.mask().value()) | field.content().value());
    const platform::PlatformStatus sent =
        write(field.reg(), ChargerByte{changed});
    if (!sent.has_value()) {
        return sent;
    }
    return verify(field);
}

// uses-cert: stamp GOLD 9808-9A9E-A20E-F696
platform::PlatformStatus Bq25896Io::verify(const FieldWrite& field)
{
    const auto actual = read(field.reg());
    if (!actual.has_value()) {
        return std::unexpected(actual.error());
    }
    if ((actual->value() & field.mask().value()) != field.content().value()) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return {};
}

}  // namespace power
