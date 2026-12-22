// uses-cert: stamp-file GOLD F92F-8724-71F1-14E6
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
// uses-cert: stamp GOLD A228-2161-91F0-A770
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
// uses-cert: stamp GOLD BD18-400F-32B8-1210
class FakeEepromBus final : public platform::II2cBus {
public:
    /// The faults to inject.
    // uses-cert: stamp GOLD 0896-537C-1574-60CB
    [[nodiscard]] EepromFaults& faults() noexcept { return faults_; }

    /// Content of the memory.
    [[nodiscard]] std::array<std::uint8_t, storage::kEepromBytes>&
    // uses-cert: stamp GOLD EEDC-E1F1-74E0-07AD
    memory() noexcept
    {
        return memory_;
    }

    /// Frames of the writes, word address first.
    [[nodiscard]] const std::vector<std::vector<std::uint8_t>>&
    // uses-cert: stamp GOLD DA9A-8568-AAB4-D099
    writes() const noexcept
    {
        return writes_;
    }

    /// Calls of any kind made on the bus.
    // uses-cert: stamp GOLD 133A-2AC7-790C-E1FA
    [[nodiscard]] std::size_t calls() const noexcept { return calls_; }

    /// Fails while the device writes.
    // uses-cert: stamp GOLD 2195-8D3A-D53C-0126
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
    // uses-cert: stamp GOLD 317A-7AD5-54DE-ACA5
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
    // uses-cert: stamp GOLD 0D3D-7B9D-1275-C439
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> read(
        core::I2cAddress, std::span<std::uint8_t>,
        platform::I2cTimeout) override
    {
        countCall();
        return std::unexpected{platform::PlatformError::BadArgument};
    }

    /// Reads from the word address on.
    // uses-cert: stamp GOLD E22E-69A0-A219-1F57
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
    // uses-cert: stamp GOLD B260-9E56-AC8D-CABA
    void countCall() noexcept { ++calls_; }

    /// Page write: the address wraps inside its page and the protected
    /// half keeps its content.
    // uses-cert: stamp GOLD 1569-B51E-3018-BD26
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
