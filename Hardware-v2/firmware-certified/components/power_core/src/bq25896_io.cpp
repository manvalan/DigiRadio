// uses-cert: stamp-file GOLD CAC4-6029-F1BB-65CC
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

// uses-cert: stamp GOLD 10F0-2DB0-7C5F-9AD4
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

// uses-cert: stamp GOLD A9B0-FF26-08B6-AB27
platform::PlatformStatus Bq25896Io::confirmIdentity()
{
    if (identity_.load() == ChargerIdentity::Unread) {
        const auto info = read(kRegPartInfo);
        if (!info.has_value()) {
            return std::unexpected(info.error());
        }
        const auto part = static_cast<PartNumber>(
            (info->value() & kPartNumberMask.value()) >> kPartNumberShift);
        identity_.store(part == PartNumber::Bq25896
                            ? ChargerIdentity::Confirmed
                            : ChargerIdentity::OtherPart);
    }
    if (identity_.load() != ChargerIdentity::Confirmed) {
        return std::unexpected(platform::PlatformError::WrongDevice);
    }
    return {};
}

// uses-cert: stamp GOLD 3B11-69EE-09A0-7409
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

// uses-cert: stamp GOLD D19F-1244-40C2-BBFC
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

// uses-cert: stamp GOLD E966-AB90-259D-7BBF
platform::PlatformStatus Bq25896Io::verify(const FieldWrite& field)
{
    const auto match = compare(field);
    if (!match.has_value()) {
        return std::unexpected(match.error());
    }
    if (*match == FieldMatch::Differs) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return {};
}

// uses-cert: stamp GOLD B1B7-E540-39C3-39E5
platform::PlatformResult<FieldMatch> Bq25896Io::compare(
    const FieldWrite& field)
{
    const auto actual = read(field.reg());
    if (!actual.has_value()) {
        return std::unexpected(actual.error());
    }
    return (actual->value() & field.mask().value()) == field.content().value()
        ? FieldMatch::Same
        : FieldMatch::Differs;
}

}  // namespace power
