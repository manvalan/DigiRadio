// uses-cert: stamp-file GOLD 1CC9-3C77-C5DD-4A17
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

}  // namespace

// uses-cert: stamp GOLD 9F2D-C7F5-57E5-4A0E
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

// uses-cert: stamp GOLD 7A11-B5EF-4745-37DD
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

// uses-cert: stamp GOLD DD47-AEA2-CEAE-2112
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
                    kPageProgramTimeoutMs);
}

// uses-cert: stamp GOLD 94F9-60B9-F633-9A08
platform::PlatformStatus SpiNorFlash::eraseSector(std::uint32_t address)
{
    if (address % kSectorBytes != 0 || !holds(address, kSectorBytes)) {
        return refused();
    }
    return runWrite(commandAt(kOpSectorErase, address),
                    kSectorEraseTimeoutMs);
}

// uses-cert: stamp GOLD A244-4EE5-C63C-C1A2
bool SpiNorFlash::holds(std::uint32_t address, std::size_t length) const
{
    if (!part_) {
        return false;
    }
    const std::uint32_t size = capacityBytes(*part_).value_or(0);
    return address <= size && length <= size - address;
}

// uses-cert: stamp GOLD 4DAF-BBDE-36A7-9709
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

// uses-cert: stamp GOLD 95CD-01FC-8514-5939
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

// uses-cert: stamp GOLD 1C78-9A0C-7760-9A0C
platform::PlatformStatus SpiNorFlash::runWrite(
    std::span<const std::uint8_t> command, std::uint32_t timeoutMs)
{
    const std::array<std::uint8_t, 1> enable{kOpWriteEnable};
    auto done = exchange(enable, {})
                    .and_then([&] { return exchange(command, {}); })
                    .and_then([&] { return waitReady(timeoutMs); });
    if (!done) {
        part_.reset();
    }
    return done;
}

// uses-cert: stamp GOLD B501-4DA4-B82F-412C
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

// uses-cert: stamp GOLD A82E-6D3B-9B6C-75D3
platform::PlatformResult<std::uint8_t> SpiNorFlash::readStatus()
{
    const std::array<std::uint8_t, 2> out{kOpReadStatus, kDummyByte};
    std::array<std::uint8_t, 2> in{};
    return exchange(out, in).transform([&in] { return in[1]; });
}

}  // namespace storage
