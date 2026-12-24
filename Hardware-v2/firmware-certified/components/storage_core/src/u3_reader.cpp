// uses-cert: stamp-file GOLD 4847-FA90-181E-AAEB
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
// uses-cert: stamp GOLD 6D47-5E8F-3895-1086
std::uint8_t opcodeOf(U3ReadCommand command) noexcept
{
    return command == U3ReadCommand::JedecId ? kOpReadJedecId
                                             : kOpReadStatus;
}

}  // namespace

// uses-cert: stamp GOLD 2C1C-8630-F6F6-28B3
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

// uses-cert: stamp GOLD 9D1C-60EB-44BF-7283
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

// uses-cert: stamp GOLD 4460-9E6B-ABD1-CB98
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

// uses-cert: stamp GOLD F76E-9537-DD39-FC01
U3BitBangReader::Sample U3BitBangReader::sample()
{
    std::array<std::uint8_t, 1> status{};
    readU3Frame(pins_, U3ReadCommand::ReadStatus, status);
    pins_.delay(kStatusGapWait);
    std::array<std::uint8_t, kJedecIdBytes> id{};
    readU3Frame(pins_, U3ReadCommand::JedecId, id);
    return {status.front(), parseJedecId(id)};
}

// uses-cert: stamp GOLD 830F-DA3E-E7D4-D7B0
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
