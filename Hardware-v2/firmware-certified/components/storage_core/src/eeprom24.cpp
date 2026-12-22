// uses-cert: stamp-file GOLD 8B5C-F347-C73B-DFAB
/// @file
/// 24AA025E64 driver: reads, page writes where needed and acknowledge
/// polling.
#include "storage/eeprom24.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

#include "platform/board_constants.hpp"
#include "platform/byte_count.hpp"

namespace storage {
namespace {

/// The failure of a call that the driver refuses.
// uses-cert: stamp GOLD F839-6A65-C19C-69CA
std::unexpected<platform::PlatformError> refused() noexcept
{
    return std::unexpected{platform::PlatformError::BadArgument};
}

/// True when length bytes from address on, at least one, end by limit.
// uses-cert: stamp GOLD 119E-B51A-34D5-8BD6
bool fits(std::uint8_t address, std::size_t length, std::size_t limit)
{
    return length > 0 && address < limit && length <= limit - address;
}

/// True when the failure of a poll is what a writing device looks like.
// uses-cert: stamp GOLD E4C4-43CE-712D-89F4
bool meansBusy(platform::PlatformError error) noexcept
{
    return error == platform::PlatformError::Nack ||
           error == platform::PlatformError::Driver;
}

}  // namespace

// uses-cert: stamp GOLD 45BD-F720-8153-51FF
EepromPageSet changedPages(
    std::span<const std::uint8_t> current,
    std::span<const std::uint8_t> wanted,
    std::uint8_t firstAddress) noexcept
{
    EepromPageSet changed;
    for (std::size_t i = 0; i < wanted.size(); ++i) {
        if (current[i] != wanted[i]) {
            changed.set((firstAddress + i) / kEepromPageBytes);
        }
    }
    return changed;
}

// uses-cert: stamp GOLD 10B7-22AF-99C5-3E9D
platform::PlatformStatus Eeprom24::read(
    std::uint8_t address, std::span<std::uint8_t> out)
{
    if (!fits(address, out.size(), kEepromBytes)) {
        return refused();
    }
    const std::array<std::uint8_t, 1> request{address};
    const auto count = bus_.writeRead(
        {platform::kAddrEeprom, request, out, kEepromTransferTimeout});
    if (!count) {
        return std::unexpected{count.error()};
    }
    if (*count != platform::byteCount(out.size())) {
        return std::unexpected{platform::PlatformError::Driver};
    }
    return {};
}

// uses-cert: stamp GOLD B174-994E-1F50-F7E3
platform::PlatformResult<Eui64> Eeprom24::readEui64()
{
    std::array<std::uint8_t, kEui64Bytes> raw{};
    return read(kEepromEuiAddress, raw).and_then([&raw] {
        return Eui64::parse(raw);
    });
}

// uses-cert: stamp GOLD 7590-ED26-A7C5-0AB0
platform::PlatformStatus Eeprom24::writeIfDifferent(
    std::uint8_t address, std::span<const std::uint8_t> wanted)
{
    if (!fits(address, wanted.size(), kEepromWritableBytes)) {
        return refused();
    }
    std::array<std::uint8_t, kEepromWritableBytes> buffer{};
    const auto current = std::span{buffer}.first(wanted.size());
    if (const auto got = read(address, current); !got) {
        return got;
    }
    const EepromPageSet changed = changedPages(current, wanted, address);
    if (changed.none()) {
        return {};
    }
    return writePages(address, wanted, changed).and_then([&] {
        return verify(address, wanted);
    });
}

// uses-cert: stamp GOLD FE24-587D-454D-AB3D
platform::PlatformStatus Eeprom24::writePages(
    std::uint8_t address, std::span<const std::uint8_t> wanted,
    const EepromPageSet& changed)
{
    for (std::size_t done = 0; done < wanted.size();) {
        const std::size_t at = address + done;
        const std::size_t length = std::min(
            kEepromPageBytes - at % kEepromPageBytes, wanted.size() - done);
        if (changed.test(at / kEepromPageBytes)) {
            const auto written = writePage(static_cast<std::uint8_t>(at),
                                           wanted.subspan(done, length));
            if (!written) {
                return written;
            }
        }
        done += length;
    }
    return {};
}

// uses-cert: stamp GOLD 6B51-C28A-BBD0-6104
platform::PlatformStatus Eeprom24::writePage(
    std::uint8_t address, std::span<const std::uint8_t> data)
{
    std::array<std::uint8_t, 1 + kEepromPageBytes> frame{address};
    std::ranges::copy(data, frame.begin() + 1);
    return bus_
        .write(platform::kAddrEeprom, std::span{frame}.first(1 + data.size()),
               kEepromTransferTimeout)
        .and_then([this] { return waitWritten(); });
}

// uses-cert: stamp GOLD E982-207C-730A-74A6
platform::PlatformStatus Eeprom24::waitWritten()
{
    const std::uint32_t start = clock_.nowMs();
    while (true) {
        const auto answer = bus_.probe(
            platform::kAddrEeprom, kEepromTransferTimeout);
        if (answer || !meansBusy(answer.error())) {
            return answer;
        }
        if (clock_.nowMs() - start >= kEepromWriteTimeoutMs) {
            return std::unexpected{platform::PlatformError::Timeout};
        }
        yield_.yieldFor(kEepromAckPollMs);
    }
}

// uses-cert: stamp GOLD 77E6-873F-D0CE-0320
platform::PlatformStatus Eeprom24::verify(
    std::uint8_t address, std::span<const std::uint8_t> wanted)
{
    std::array<std::uint8_t, kEepromWritableBytes> buffer{};
    const auto stored = std::span{buffer}.first(wanted.size());
    if (const auto got = read(address, stored); !got) {
        return got;
    }
    if (!std::ranges::equal(stored, wanted)) {
        return std::unexpected{platform::PlatformError::Driver};
    }
    return {};
}

}  // namespace storage
