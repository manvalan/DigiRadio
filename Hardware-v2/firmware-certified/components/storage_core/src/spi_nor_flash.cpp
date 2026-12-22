// uses-cert: stamp-file GOLD 6247-55BC-C659-B3B0
/// @file
/// SPI NOR flash driver: identity gate, commands and cooperative wait.
#include "storage/spi_nor_flash.hpp"

#include <algorithm>
#include <array>

#include "storage/write_plan_constants.hpp"
#include "platform/byte_count.hpp"

namespace storage {
namespace {

/// Opcode followed by the address, most significant byte first.
// uses-cert: stamp GOLD 831C-275B-7F9D-2308
std::array<std::uint8_t, kCommandBytes> commandAt(
    std::uint8_t opcode, std::uint32_t address) noexcept
{
    std::array<std::uint8_t, kCommandBytes> command{opcode};
    for (std::size_t i = kAddressBytes; i > 0; --i) {
        command[i] = static_cast<std::uint8_t>(address);
        address >>= kAddressByteBits;
    }
    return command;
}

/// The failure of a call that the driver refuses.
// uses-cert: stamp GOLD 64CF-E06F-71B8-EE7B
std::unexpected<platform::PlatformError> refused() noexcept
{
    return std::unexpected{platform::PlatformError::BadArgument};
}

/// Fails with WriteProtected unless the status shows writing enabled.
// uses-cert: stamp GOLD AA01-590F-7EB4-9FB5
platform::PlatformStatus requireWriteEnabled(std::uint8_t status) noexcept
{
    if ((status & kWelBit) == 0) {
        return std::unexpected{platform::PlatformError::WriteProtected};
    }
    return {};
}

/// Reads one page or less and fails with Driver unless it equals expected.
// uses-cert: stamp GOLD 55B7-0BEE-FECF-5CD3
platform::PlatformStatus compareAt(SpiNorFlash& flash, std::uint32_t address,
                                   std::span<const std::uint8_t> expected)
{
    std::array<std::uint8_t, kPageBytes> actual{};
    const auto held = std::span{actual}.first(expected.size());
    const auto count = flash.read(address, held);
    if (!count) {
        return std::unexpected{count.error()};
    }
    if (!std::ranges::equal(held, expected)) {
        return std::unexpected{platform::PlatformError::Driver};
    }
    return {};
}

/// Reads the flash back a pattern at a time and stops at the first failure.
// uses-cert: stamp GOLD F716-4F1E-9ED9-F4DA
platform::PlatformStatus readBack(SpiNorFlash& flash,
                                  const ExpectedContent& expected)
{
    platform::PlatformStatus result{};
    for (std::size_t i = 0; result && i < expected.repeats; ++i) {
        const auto offset =
            static_cast<std::uint32_t>(i * expected.pattern.size());
        result = compareAt(flash, expected.address + offset, expected.pattern);
    }
    return result;
}

}  // namespace

// uses-cert: stamp GOLD 3500-C414-E20F-7240
platform::PlatformStatus SpiNorFlash::identify(
    std::span<const FlashPart> accepted)
{
    part_.reset();
    lastReadId_.reset();
    const std::array<std::uint8_t, 1 + kJedecIdBytes> out{kOpReadJedecId};
    std::array<std::uint8_t, 1 + kJedecIdBytes> in{};
    if (const auto sent = exchange(out, in); !sent) {
        return sent;
    }
    lastReadId_ = parseJedecId(std::span{in}.last<kJedecIdBytes>());
    const FlashPart found = storage::identify(*lastReadId_);
    if (found == FlashPart::Absent) {
        return std::unexpected{platform::PlatformError::Nack};
    }
    if (!capacityBytes(found) || !std::ranges::contains(accepted, found)) {
        return refused();
    }
    part_ = found;
    return {};
}

// uses-cert: stamp GOLD FDFC-6FC3-E55D-5407
platform::PlatformResult<std::size_t> SpiNorFlash::read(
    std::uint32_t address, std::span<std::uint8_t> out)
{
    if (!holds(address, out.size())) {
        return refused();
    }
    for (std::size_t done = 0; done < out.size(); done += kPageBytes) {
        const auto length =
            std::min<std::size_t>(kPageBytes, out.size() - done);
        const auto chunk = readChunk(
            address + static_cast<std::uint32_t>(done),
            out.subspan(done, length));
        if (!chunk) {
            return std::unexpected{chunk.error()};
        }
    }
    return out.size();
}

// uses-cert: stamp GOLD A7D1-32A2-C10B-306F
platform::PlatformStatus SpiNorFlash::programPage(
    std::uint32_t address, std::span<const std::uint8_t> data)
{
    const std::size_t room = kPageBytes - address % kPageBytes;
    if (data.empty() || data.size() > room || !holds(address, data.size())) {
        return refused();
    }
    std::array<std::uint8_t, kCommandBytes + kPageBytes> frame{};
    const auto command = commandAt(kOpPageProgram, address);
    const auto body = std::ranges::copy(command, frame.begin()).out;
    std::ranges::copy(data, body);
    return runWrite(std::span{frame}.first(kCommandBytes + data.size()),
                    kPageProgramTimeoutMs,
                    {.address = address, .pattern = data, .repeats = 1});
}

// uses-cert: stamp GOLD 0770-4994-D30E-3A72
platform::PlatformStatus SpiNorFlash::eraseSector(std::uint32_t address)
{
    if (address % kSectorBytes != 0 || !holds(address, kSectorBytes)) {
        return refused();
    }
    std::array<std::uint8_t, kPageBytes> erased{};
    erased.fill(kErasedByte);
    return runWrite(commandAt(kOpSectorErase, address), kSectorEraseTimeoutMs,
                    {.address = address,
                     .pattern = erased,
                     .repeats = kSectorBytes / kPageBytes});
}

// uses-cert: stamp GOLD 28EA-8F9F-2929-4BC7
bool SpiNorFlash::holds(std::uint32_t address, std::size_t length) const
{
    if (!part_) {
        return false;
    }
    const auto size = static_cast<std::uint32_t>(
        capacityBytes(*part_).value_or(core::Size<core::bytes>{0}).value());
    return address <= size && length <= size - address;
}

// uses-cert: stamp GOLD 8781-39D5-3D66-B00F
platform::PlatformStatus SpiNorFlash::exchange(
    std::span<const std::uint8_t> out, std::span<std::uint8_t> in)
{
    const auto count = spi_.transfer(out, in);
    if (!count) {
        return std::unexpected{count.error()};
    }
    if (*count != platform::byteCount(in.size())) {
        return std::unexpected{platform::PlatformError::Driver};
    }
    return {};
}

// uses-cert: stamp GOLD 7F03-941E-B3E6-DB69
platform::PlatformStatus SpiNorFlash::readChunk(
    std::uint32_t address, std::span<std::uint8_t> out)
{
    std::array<std::uint8_t, kCommandBytes + kPageBytes> frame{};
    std::array<std::uint8_t, kCommandBytes + kPageBytes> reply{};
    std::ranges::copy(commandAt(kOpReadData, address), frame.begin());
    const std::size_t length = kCommandBytes + out.size();
    const auto sent = exchange(std::span{frame}.first(length),
                               std::span{reply}.first(length));
    if (sent) {
        std::ranges::copy(
            std::span{reply}.subspan(kCommandBytes, out.size()), out.begin());
    }
    return sent;
}

// uses-cert: stamp GOLD 4679-C4E6-61D3-1869
platform::PlatformStatus SpiNorFlash::runWrite(
    std::span<const std::uint8_t> command, std::uint32_t timeoutMs,
    const ExpectedContent& expected)
{
    const std::array<std::uint8_t, 1> enable{kOpWriteEnable};
    auto done = exchange(enable, {})
                    .and_then([&] { return readStatus(); })
                    .and_then(requireWriteEnabled)
                    .and_then([&] { return exchange(command, {}); })
                    .and_then([&] { return waitReady(timeoutMs); })
                    .and_then([&] { return readBack(*this, expected); });
    if (!done && done.error() != platform::PlatformError::WriteProtected) {
        part_.reset();
    }
    return done;
}

// uses-cert: stamp GOLD 4777-F451-4781-7DEA
platform::PlatformStatus SpiNorFlash::waitReady(std::uint32_t timeoutMs)
{
    const std::uint32_t start = clock_.nowMs();
    while (true) {
        const auto status = readStatus();
        if (!status) {
            return std::unexpected{status.error()};
        }
        if ((*status & kWipBit) == 0) {
            return {};
        }
        if (clock_.nowMs() - start >= timeoutMs) {
            return std::unexpected{platform::PlatformError::Timeout};
        }
        yield_.yieldFor(kStatusPollMs);
    }
}

// uses-cert: stamp GOLD 61C9-4039-0151-D02D
platform::PlatformResult<std::uint8_t> SpiNorFlash::readStatus()
{
    const std::array<std::uint8_t, 2> out{kOpReadStatus, kDummyByte};
    std::array<std::uint8_t, 2> in{};
    return exchange(out, in).transform([&in] { return in[1]; });
}

}  // namespace storage
