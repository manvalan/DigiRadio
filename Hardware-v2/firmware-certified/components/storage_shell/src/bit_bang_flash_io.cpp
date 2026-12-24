// uses-cert: stamp-file GOLD ABE4-5DBA-BA2E-ADE4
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
// uses-cert: stamp GOLD 2B5D-5851-4C75-5404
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
// uses-cert: stamp GOLD 807C-0D38-CB34-8F9E
storage::U3Address advanced(storage::U3Address from, std::size_t count)
{
    const core::Size<core::bytes> step{static_cast<std::int64_t>(count)};
    return storage::U3Address::make(from.offset() + step).value();
}

/// The size of a span as a quantity.
// uses-cert: stamp GOLD AC12-AD32-3754-068E
core::Size<core::bytes> sizeOf(std::span<const std::uint8_t> bytes)
{
    return core::Size<core::bytes>{static_cast<std::int64_t>(bytes.size())};
}

/// Sends a command and an address, with CS left low.
// uses-cert: stamp GOLD 792E-A66E-98EF-FE10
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
// uses-cert: stamp GOLD 5B66-E449-49C7-9BCA
std::uint8_t status(storage::IU3ReadPins& pins)
{
    pins.setCs(core::PinLevel::Low);
    pins.clockOut(storage::opcodeOf(U3Command::ReadStatus));
    const std::uint8_t value = pins.clockIn();
    pins.setCs(core::PinLevel::High);
    return value;
}

/// Busy when the lease was not given.
// uses-cert: stamp GOLD 3D70-4AD2-34F3-4393
platform::PlatformStatus busy()
{
    return std::unexpected{platform::PlatformError::Busy};
}

}  // namespace

// uses-cert: stamp GOLD E809-9D7A-8EBD-E5DF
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

// uses-cert: stamp GOLD 072B-6C1E-87B4-6975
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

// uses-cert: stamp GOLD A7D7-652A-7224-C574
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

// uses-cert: stamp GOLD A66D-522F-B740-648D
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

// uses-cert: stamp GOLD F592-0C45-E23A-FC00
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

// uses-cert: stamp GOLD 025A-5BE2-07B5-1764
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

// uses-cert: stamp GOLD 33F9-AEEB-C20A-FF7C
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

// uses-cert: stamp GOLD 255C-6221-7D3A-58FB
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

// uses-cert: stamp GOLD E30E-1386-A696-2897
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

// uses-cert: stamp GOLD 8A7D-8BAE-36C1-38EE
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
