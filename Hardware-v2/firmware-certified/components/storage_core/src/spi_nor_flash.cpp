// uses-cert: stamp-file GOLD 0552-268F-CB8E-6B52
/// @file
/// SPI NOR flash driver: identity gate, commands and cooperative wait.
#include "storage/spi_nor_flash.hpp"

#include <algorithm>
#include <array>

#include "storage/write_plan_constants.hpp"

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

// uses-cert: stamp GOLD 1938-FB1D-FAB8-47C2
platform::PlatformStatus SpiNorFlash::identify(
    std::span<const FlashPart> accepted)
{
    part_.reset();
    const std::array<std::uint8_t, 1 + kJedecIdBytes> out{kOpReadJedecId};
    std::array<std::uint8_t, 1 + kJedecIdBytes> in{};
    if (const auto sent = exchange(out, in); !sent) {
        return sent;
    }
    const FlashPart found = storage::identify(
        parseJedecId(std::span{in}.last<kJedecIdBytes>()));
    if (found == FlashPart::Absent) {
        return std::unexpected{platform::PlatformError::Nack};
    }
    if (!capacityBytes(found) || !std::ranges::contains(accepted, found)) {
        return refused();
    }
    part_ = found;
    return {};
}

// uses-cert: stamp GOLD 9AF5-3311-E88B-A5FF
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

// uses-cert: stamp GOLD 050F-73F5-938A-9FF3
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

// uses-cert: stamp GOLD B650-91F8-DCA4-0336
platform::PlatformStatus SpiNorFlash::eraseSector(std::uint32_t address)
{
    if (address % kSectorBytes != 0 || !holds(address, kSectorBytes)) {
        return refused();
    }
    return runWrite(commandAt(kOpSectorErase, address),
                    kSectorEraseTimeoutMs);
}

// uses-cert: stamp GOLD 8520-F53A-8592-51C8
bool SpiNorFlash::holds(std::uint32_t address, std::size_t length) const
{
    if (!part_) {
        return false;
    }
    const std::uint32_t size = capacityBytes(*part_).value_or(0);
    return address <= size && length <= size - address;
}

// uses-cert: stamp GOLD 0974-6D70-B10C-B457
platform::PlatformStatus SpiNorFlash::exchange(
    std::span<const std::uint8_t> out, std::span<std::uint8_t> in)
{
    const auto count = spi_.transfer(out, in);
    if (!count) {
        return std::unexpected{count.error()};
    }
    if (*count != in.size()) {
        return std::unexpected{platform::PlatformError::Driver};
    }
    return {};
}

// uses-cert: stamp GOLD E200-98DF-D47A-9E61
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

// uses-cert: stamp GOLD 3B43-3EA2-387E-CB6A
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

// uses-cert: stamp GOLD 3AF7-4EA9-7C12-5B26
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

// uses-cert: stamp GOLD 238B-308C-9F55-72DB
platform::PlatformResult<std::uint8_t> SpiNorFlash::readStatus()
{
    const std::array<std::uint8_t, 2> out{kOpReadStatus, kDummyByte};
    std::array<std::uint8_t, 2> in{};
    return exchange(out, in).transform([&in] { return in[1]; });
}

}  // namespace storage
