// uses-cert: stamp-file GOLD 8EFB-19DA-B1ED-80C1
/// @file
/// Test double of the I2C bus with a 24AA025E64 on it.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "platform/board_constants.hpp"
#include "platform/byte_count.hpp"
#include "platform/i2c_bus.hpp"
#include "storage/eeprom24_constants.hpp"

namespace storage_test {

/// What a test can make go wrong.
// uses-cert: stamp GOLD 151A-4D7A-76B5-F2A4
struct EepromFaults {
    /// Polls that fail after each write, as during the write cycle.
    std::uint32_t busyPolls = 0;
    /// How a poll of a busy device fails.
    platform::PlatformError busyError = platform::PlatformError::Nack;
    /// Bytes missing from every read.
    std::size_t shortBy = 0;
    /// Failure of every read.
    std::optional<platform::PlatformError> reading;
    /// Failure of every write.
    std::optional<platform::PlatformError> writing;
    /// Acknowledges writes without storing them.
    bool forgetsWrites = false;
};

/// 256 bytes with 16 byte pages that wrap, a protected upper half and a
/// device that does not answer while it writes.
// uses-cert: stamp GOLD A2B9-4D88-71E7-52E3
class FakeEepromBus final : public platform::II2cBus {
public:
    /// The faults to inject.
    // uses-cert: stamp GOLD C9F3-9905-233F-E93A
    [[nodiscard]] EepromFaults& faults() noexcept { return faults_; }

    /// Content of the memory.
    [[nodiscard]] std::array<std::uint8_t, storage::kEepromBytes>&
    // uses-cert: stamp GOLD 2328-9BF8-4A56-2417
    memory() noexcept
    {
        return memory_;
    }

    /// Frames of the writes, word address first.
    [[nodiscard]] const std::vector<std::vector<std::uint8_t>>&
    // uses-cert: stamp GOLD 0801-34E3-F4BE-A523
    writes() const noexcept
    {
        return writes_;
    }

    /// Calls of any kind made on the bus.
    // uses-cert: stamp GOLD 79F0-D955-FCB1-D37C
    [[nodiscard]] std::size_t calls() const noexcept { return calls_; }

    /// Fails while the device writes.
    // uses-cert: stamp GOLD 538A-7D6A-514D-198B
    [[nodiscard]] platform::PlatformStatus probe(
        core::I2cAddress address, platform::I2cTimeout) override
    {
        countCall();
        if (address != platform::kAddrEeprom) {
            return std::unexpected{platform::PlatformError::Nack};
        }
        if (pending_ > 0) {
            --pending_;
            return std::unexpected{faults_.busyError};
        }
        return {};
    }

    /// Stores the bytes as the device would.
    // uses-cert: stamp GOLD E283-9CE3-BAF2-D2BA
    [[nodiscard]] platform::PlatformStatus write(
        core::I2cAddress address, std::span<const std::uint8_t> data,
        platform::I2cTimeout) override
    {
        countCall();
        if (address != platform::kAddrEeprom || pending_ > 0) {
            return std::unexpected{platform::PlatformError::Nack};
        }
        if (faults_.writing) {
            return std::unexpected{*faults_.writing};
        }
        writes_.emplace_back(data.begin(), data.end());
        store(data);
        pending_ = faults_.busyPolls;
        return {};
    }

    /// The driver always names the word address, so this is never valid.
    // uses-cert: stamp GOLD 76F9-E873-6525-CF56
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> read(
        core::I2cAddress, std::span<std::uint8_t>,
        platform::I2cTimeout) override
    {
        countCall();
        return std::unexpected{platform::PlatformError::BadArgument};
    }

    /// Reads from the word address on.
    // uses-cert: stamp GOLD C5DE-25D2-E326-D9DA
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> writeRead(
        const platform::I2cExchange& exchange) override
    {
        countCall();
        if (exchange.address != platform::kAddrEeprom || pending_ > 0) {
            return std::unexpected{platform::PlatformError::Nack};
        }
        if (faults_.reading) {
            return std::unexpected{*faults_.reading};
        }
        const std::size_t count = exchange.reply.size() - faults_.shortBy;
        for (std::size_t i = 0; i < count; ++i) {
            exchange.reply[i] = memory_.at(exchange.request.front() + i);
        }
        return platform::byteCount(count);
    }

private:
    /// Notes one call on the bus.
    // uses-cert: stamp GOLD 809B-CCC2-AA6F-FA02
    void countCall() noexcept { ++calls_; }

    /// Page write: the address wraps inside its page and the protected
    /// half keeps its content.
    // uses-cert: stamp GOLD 29AE-22D4-D154-9E2A
    void store(std::span<const std::uint8_t> frame)
    {
        const std::size_t first = frame.front();
        const std::size_t page = first - first % storage::kEepromPageBytes;
        if (faults_.forgetsWrites) {
            return;
        }
        for (std::size_t i = 1; i < frame.size(); ++i) {
            const std::size_t at =
                page + (first + i - 1) % storage::kEepromPageBytes;
            if (at < storage::kEepromWritableBytes) {
                memory_.at(at) = frame[i];
            }
        }
    }

    std::array<std::uint8_t, storage::kEepromBytes> memory_{};
    std::vector<std::vector<std::uint8_t>> writes_;
    EepromFaults faults_;
    std::uint32_t pending_ = 0;
    std::size_t calls_ = 0;
};

}  // namespace storage_test
