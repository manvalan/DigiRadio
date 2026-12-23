// uses-cert: stamp-file GOLD C502-0A6E-4D3D-DDDC
/// @file
/// Status, ID, let the pads go.
#include "storage/u3_reader.hpp"

#include <algorithm>
#include <array>
#include <expected>

#include "storage/spi_nor_constants.hpp"
#include "storage/u3_constants.hpp"
#include "storage/u3_read_constants.hpp"
#include "storage/u3_recovery.hpp"

namespace storage {
namespace {

/// The byte of a command; whatever the value, it is one of the two.
// uses-cert: stamp GOLD 002C-7134-4A96-21DF
std::uint8_t opcodeOf(U3ReadCommand command) noexcept
{
    return command == U3ReadCommand::JedecId ? kOpReadJedecId
                                             : kOpReadStatus;
}

}  // namespace

// uses-cert: stamp GOLD ACC8-A19A-43CF-F0CA
void readU3Frame(IU3ReadPins& pins, U3ReadCommand command,
                 std::span<std::uint8_t> reply)
{
    pins.setCs(core::PinLevel::Low);
    pins.clockOut(opcodeOf(command));
    for (std::uint8_t& byte : reply) {
        byte = pins.clockIn();
    }
    pins.setCs(core::PinLevel::High);
}

// uses-cert: stamp GOLD 68C1-90C9-6304-DEDE
U3Look U3BitBangReader::look()
{
    const auto idle = recoverU3(pins_);
    if (!idle) {
        pins_.park();
        return {std::unexpected{platform::PlatformError::NotPowered},
                {},
                U3Probe::failed()};
    }
    U3Look found = judged(sample());
    pins_.park();
    found.idle = *idle;
    return found;
}

// uses-cert: stamp GOLD A623-7CC9-22DC-CF3B
platform::PlatformResult<JedecId> U3BitBangReader::readId()
{
    if (const auto claimed = pins_.claim(); !claimed) {
        pins_.park();
        return std::unexpected{claimed.error()};
    }
    pins_.delay(kClaimWait);
    const Sample seen = sample();
    pins_.park();
    return seen.id;
}

// uses-cert: stamp GOLD 49CB-F4BD-0C8C-866F
U3BitBangReader::Sample U3BitBangReader::sample()
{
    std::array<std::uint8_t, 1> status{};
    readU3Frame(pins_, U3ReadCommand::ReadStatus, status);
    pins_.delay(kStatusGapWait);
    std::array<std::uint8_t, kJedecIdBytes> id{};
    readU3Frame(pins_, U3ReadCommand::JedecId, id);
    return {status.front(), parseJedecId(id)};
}

// uses-cert: stamp GOLD EE84-7D0B-6642-7A5C
U3Look U3BitBangReader::judged(const Sample& seen)
{
    const FlashPart part = identify(seen.id);
    const std::unexpected refused{platform::PlatformError::BadArgument};
    if (!std::ranges::contains(kU3Parts, part)) {
        return {refused, {{}, seen.id}, U3Probe::read(seen.id)};
    }
    if ((seen.status & kWipBit) != 0) {
        return {refused, {part, seen.id}, U3Probe::busy(seen.id)};
    }
    return {{}, {part, seen.id}, U3Probe::read(seen.id)};
}

}  // namespace storage
