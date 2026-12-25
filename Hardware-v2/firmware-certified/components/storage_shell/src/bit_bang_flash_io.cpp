// uses-cert: stamp-file GOLD B539-7114-E9CB-3062
/// @file
/// The transport of the filesystem to U3 on the pads driven by hand.

#include "storage_shell/bit_bang_flash_io.hpp"

#include <algorithm>
#include <array>

#include "storage/flash_ids.hpp"
#include "storage/fs_region.hpp"
#include "storage/jedec_id.hpp"
#include "storage/spi_nor_constants.hpp"
#include "storage/write_plan_constants.hpp"
#include "storage_shell/bit_bang_flash_constants.hpp"

namespace storage_shell {

namespace {

using storage::U3Command;

/// A page of erased bytes, to compare an erased sector with.
constexpr auto kErasedPage = [] {
    std::array<std::uint8_t, storage::kPageBytes> page{};
    page.fill(storage::kErasedByte);
    return page;
}();

/// The address bytes of a U3 address, most significant first.
// uses-cert: stamp GOLD 6058-9DA9-F24C-E02E
std::array<std::uint8_t, storage::kAddressBytes> addressBytes(
    storage::U3Address address)
{
    const auto value = static_cast<std::uint32_t>(
        (address.offset() - storage::kU3FsRegion.start()).value());
    std::array<std::uint8_t, storage::kAddressBytes> bytes{};
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        const std::size_t shift =
            (bytes.size() - 1 - i) * storage::kAddressByteBits;
        bytes[i] = static_cast<std::uint8_t>(value >> shift);
    }
    return bytes;
}

/// The address count bytes later.
// uses-cert: stamp GOLD C81F-FFBF-7212-2B20
storage::U3Address advanced(storage::U3Address from, std::size_t count)
{
    const core::Size<core::bytes> step{static_cast<std::int64_t>(count)};
    return storage::U3Address::make(from.offset() + step).value();
}

/// The size of a span as a quantity.
// uses-cert: stamp GOLD E074-8FB4-D14B-AE55
core::Size<core::bytes> sizeOf(std::span<const std::uint8_t> bytes)
{
    return core::Size<core::bytes>{static_cast<std::int64_t>(bytes.size())};
}

/// Sends a command and an address, with CS left low.
// uses-cert: stamp GOLD DCF4-DCE4-8A6B-AFA5
void startAddressed(storage::IU3ReadPins& pins, U3Command command,
                    storage::U3Address address)
{
    pins.setCs(core::PinLevel::Low);
    pins.clockOut(storage::opcodeOf(command));
    for (const std::uint8_t byte : addressBytes(address)) {
        pins.clockOut(byte);
    }
}

/// Status register 1.
// uses-cert: stamp GOLD DAA8-0B63-9D11-0379
std::uint8_t status(storage::IU3ReadPins& pins)
{
    pins.setCs(core::PinLevel::Low);
    pins.clockOut(storage::opcodeOf(U3Command::ReadStatus));
    const std::uint8_t value = pins.clockIn();
    pins.setCs(core::PinLevel::High);
    return value;
}

/// Busy when the lease was not given.
// uses-cert: stamp GOLD 5E55-1079-267E-D371
platform::PlatformStatus busy()
{
    return std::unexpected{platform::PlatformError::Busy};
}

}  // namespace

// uses-cert: stamp GOLD 8EB4-75FD-5FB4-C103
platform::PlatformStatus BitBangFlashIo::read(storage::U3Address from,
                                              std::span<std::uint8_t> out)
{
    if (!from.holds(sizeOf(out))) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    const auto lease = parts_.lock.acquire(kPadLeaseWait);
    if (!lease) {
        return busy();
    }
    const auto done = parts_.pins.claim().and_then(
        [&] { return readHeld(from, out); });
    parts_.pins.park();
    return done;
}

// uses-cert: stamp GOLD A181-B5F2-DF23-A9AC
platform::PlatformStatus BitBangFlashIo::program(
    storage::PageAddress at, std::span<const std::uint8_t> data)
{
    if (data.empty() || data.size() > storage::kPageBytes) {
        return std::unexpected{platform::PlatformError::BadArgument};
    }
    const auto lease = parts_.lock.acquire(kPadLeaseWait);
    if (!lease) {
        return busy();
    }
    const auto done = parts_.pins.claim().and_then(
        [&] { return programHeld(at, data); });
    parts_.pins.park();
    return done;
}

// uses-cert: stamp GOLD 8825-7D62-CD9E-ACBF
platform::PlatformStatus BitBangFlashIo::eraseSector(
    storage::SectorAddress at)
{
    const auto lease = parts_.lock.acquire(kPadLeaseWait);
    if (!lease) {
        return busy();
    }
    const auto done =
        parts_.pins.claim().and_then([&] { return eraseHeld(at); });
    parts_.pins.park();
    parts_.heartbeat.beat();
    return done;
}

// uses-cert: stamp GOLD 580D-4C42-312A-7162
platform::PlatformResult<storage::JedecId> BitBangFlashIo::identity()
{
    const auto lease = parts_.lock.acquire(kPadLeaseWait);
    if (!lease) {
        return std::unexpected{platform::PlatformError::Busy};
    }
    std::array<std::uint8_t, storage::kJedecIdBytes> id{};
    const auto done = parts_.pins.claim().and_then([&] {
        return waitIdle(kProgramIdleLimit);
    });
    if (done) {
        parts_.pins.setCs(core::PinLevel::Low);
        parts_.pins.clockOut(storage::opcodeOf(U3Command::ReadId));
        std::ranges::generate(id, [&] { return parts_.pins.clockIn(); });
        parts_.pins.setCs(core::PinLevel::High);
    }
    parts_.pins.park();
    return done.transform([&] { return storage::parseJedecId(id); });
}

// uses-cert: stamp GOLD F100-CFAB-8334-24D8
platform::PlatformStatus BitBangFlashIo::readHeld(
    storage::U3Address from, std::span<std::uint8_t> out)
{
    for (std::size_t first = 0; first < out.size();
         first += kReadChunkBytes) {
        const auto part = out.subspan(
            first, std::min(kReadChunkBytes, out.size() - first));
        startAddressed(parts_.pins, U3Command::Read, advanced(from, first));
        std::ranges::generate(part, [&] { return parts_.pins.clockIn(); });
        parts_.pins.setCs(core::PinLevel::High);
        parts_.heartbeat.beat();
    }
    return {};
}

// uses-cert: stamp GOLD 83D7-8CC9-D2B8-971D
platform::PlatformStatus BitBangFlashIo::enableWrite()
{
    parts_.pins.setCs(core::PinLevel::Low);
    parts_.pins.clockOut(storage::opcodeOf(U3Command::WriteEnable));
    parts_.pins.setCs(core::PinLevel::High);
    if ((status(parts_.pins) & storage::kWelBit) == 0) {
        return std::unexpected{platform::PlatformError::WriteProtected};
    }
    return {};
}

// uses-cert: stamp GOLD 0B57-62B2-698D-360E
platform::PlatformStatus BitBangFlashIo::waitIdle(
    core::Delay<core::ms> limit)
{
    const auto start = parts_.clock.now();
    while ((status(parts_.pins) & storage::kWipBit) != 0) {
        if (parts_.clock.now() - start > limit) {
            return std::unexpected{platform::PlatformError::Timeout};
        }
        parts_.yield.yieldFor(kIdlePollMs);
    }
    return {};
}

// uses-cert: stamp GOLD 4265-F538-7C25-43EC
platform::PlatformStatus BitBangFlashIo::programHeld(
    storage::PageAddress at, std::span<const std::uint8_t> data)
{
    return enableWrite()
        .and_then([&] {
            startAddressed(parts_.pins, U3Command::PageProgram, at.address());
            std::ranges::for_each(
                data, [&](std::uint8_t b) { parts_.pins.clockOut(b); });
            parts_.pins.setCs(core::PinLevel::High);
            return waitIdle(kProgramIdleLimit);
        })
        .and_then([&] { return readBack(at.address(), data); });
}

// uses-cert: stamp GOLD DD83-3B55-05B7-349B
platform::PlatformStatus BitBangFlashIo::eraseHeld(storage::SectorAddress at)
{
    auto done = enableWrite().and_then([&] {
        startAddressed(parts_.pins, U3Command::SectorErase, at.address());
        parts_.pins.setCs(core::PinLevel::High);
        return waitIdle(kEraseIdleLimit);
    });
    for (std::size_t first = 0; done && first < storage::kSectorBytes;
         first += storage::kPageBytes) {
        done = readBack(advanced(at.address(), first), kErasedPage);
    }
    return done;
}

// uses-cert: stamp GOLD 21B6-841B-53BF-D899
platform::PlatformStatus BitBangFlashIo::readBack(
    storage::U3Address from, std::span<const std::uint8_t> expected)
{
    std::array<std::uint8_t, storage::kPageBytes> seen{};
    const auto part = std::span{seen}.first(expected.size());
    startAddressed(parts_.pins, U3Command::Read, from);
    std::ranges::generate(part, [&] { return parts_.pins.clockIn(); });
    parts_.pins.setCs(core::PinLevel::High);
    if (!std::ranges::equal(part, expected)) {
        return std::unexpected{platform::PlatformError::Driver};
    }
    return {};
}

}  // namespace storage_shell
