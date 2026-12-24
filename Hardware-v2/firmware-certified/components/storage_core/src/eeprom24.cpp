// uses-cert: stamp-file GOLD 7265-741D-F64E-8097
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
// uses-cert: stamp GOLD 5078-E063-E175-40BD
std::unexpected<platform::PlatformError> refused() noexcept
{
    return std::unexpected{platform::PlatformError::BadArgument};
}

/// True when length bytes from address on, at least one, end by limit.
// uses-cert: stamp GOLD 416E-A9CA-9E71-0C32
bool fits(std::uint8_t address, std::size_t length, std::size_t limit)
{
    return length > 0 && address < limit && length <= limit - address;
}

/// True when the failure of a poll is what a writing device looks like.
// uses-cert: stamp GOLD 0A27-3B32-4A0A-8FC6
bool meansBusy(platform::PlatformError error) noexcept
{
    return error == platform::PlatformError::Nack ||
           error == platform::PlatformError::Driver;
}

}  // namespace

// uses-cert: stamp GOLD 5A4D-963D-A86B-3044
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

// uses-cert: stamp GOLD 1042-46AB-2824-0FAF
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

// uses-cert: stamp GOLD 3B4A-BF74-9535-E5F2
platform::PlatformResult<Eui64> Eeprom24::readEui64()
{
    std::array<std::uint8_t, kEui64Bytes> raw{};
    return read(kEepromEuiAddress, raw).and_then([&raw] {
        return Eui64::parse(raw);
    });
}

// uses-cert: stamp GOLD F9D6-45B0-6B96-9A7B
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

// uses-cert: stamp GOLD 60F4-FF09-50D1-41B6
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

// uses-cert: stamp GOLD E350-4803-DE19-ACA0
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

// uses-cert: stamp GOLD A48A-B01C-7604-40AD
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

// uses-cert: stamp GOLD B7FB-B502-7FD4-B64E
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
