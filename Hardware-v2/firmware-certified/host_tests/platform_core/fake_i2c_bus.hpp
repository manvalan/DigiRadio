// uses-cert: stamp-file GOLD BEEA-DB0C-7EFC-84C2
/// @file
/// Test double of the I2C bus. Each device keeps a register map: the first
/// byte of a write names the register, the rest of the write is its value.
/// A read returns the register that the last write or exchange selected.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "platform/byte_count.hpp"
#include "platform/i2c_bus.hpp"
#include "platform/platform_error.hpp"

namespace platform_test {

/// Names of the calls, as they appear in the call log.
constexpr char kCallProbe[] = "probe";
constexpr char kCallWrite[] = "write";
constexpr char kCallRead[] = "read";
constexpr char kCallWriteRead[] = "writeRead";

/// I2C bus fake. A device answers only when it was added or given a
/// register. Timing is not modelled, so the timeout is accepted and ignored.
/// Bookkeeping is mutable, so that the value-returning calls stay queries.
// uses-cert: stamp GOLD B811-35F8-47A6-3238
class FakeI2cBus final : public platform::II2cBus {
public:
    /// Adds a device that acknowledges at the address.
    // uses-cert: stamp GOLD 0DD1-688F-8836-93D8
    void addDevice(core::I2cAddress address) { devices_.try_emplace(address); }

    /// Sets the bytes that a register of the device returns. The device is
    /// added if it is not there yet.
    // uses-cert: stamp GOLD CE45-D9A4-E1D5-0154
    void setRegister(core::I2cAddress address, std::uint8_t reg,
                     std::vector<std::uint8_t> bytes)
    {
        devices_[address].setRegister(reg, std::move(bytes));
    }

    /// Makes the next call fail with the given error. Only that one call is
    /// affected.
    // uses-cert: stamp GOLD 8871-8CDC-B52C-824C
    void failNext(platform::PlatformError error) noexcept { forced_ = error; }

    /// Names of the calls made so far, oldest first.
    // uses-cert: stamp GOLD 9E8E-F089-D822-5517
    [[nodiscard]] const std::vector<std::string>& calls() const noexcept
    {
        return calls_;
    }

    /// Number of calls that returned an error, forced or NACK.
    // uses-cert: stamp GOLD 8442-D59C-1C0A-92FC
    [[nodiscard]] std::size_t errorCount() const noexcept { return errors_; }

    /// Records the call and acknowledges when the device is present.
    // uses-cert: stamp GOLD 98B5-001C-DC8A-038E
    [[nodiscard]] platform::PlatformStatus probe(
        core::I2cAddress address, platform::I2cTimeout) override
    {
        logCall(kCallProbe);
        if (const auto error = reject(address)) {
            return std::unexpected(*error);
        }
        return {};
    }

    /// Records the call and stores the value of the register named by the
    /// first byte of data.
    // uses-cert: stamp GOLD D93D-EE29-7FA3-8A40
    [[nodiscard]] platform::PlatformStatus write(
        core::I2cAddress address, std::span<const std::uint8_t> data,
        platform::I2cTimeout) override
    {
        logCall(kCallWrite);
        if (const auto error = reject(address)) {
            return std::unexpected(*error);
        }
        if (data.empty()) {
            return std::unexpected(countError(
                platform::PlatformError::BadArgument));
        }
        devices_.at(address).store(data);
        return {};
    }

    /// Records the call and reads the register that the last write selected.
    // uses-cert: stamp GOLD 57F6-4FF2-7DAF-B6E8
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> read(
        core::I2cAddress address, std::span<std::uint8_t> buffer,
        platform::I2cTimeout) override
    {
        logCall(kCallRead);
        if (const auto error = reject(address)) {
            return std::unexpected(*error);
        }
        return platform::byteCount(
            devices_.at(address).copySelected(buffer));
    }

    /// Records the call, selects the register named by the first byte of
    /// the request, and returns its value.
    // uses-cert: stamp GOLD 7E74-53A5-1D18-D6FF
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> writeRead(
        const platform::I2cExchange& exchange) override
    {
        logCall(kCallWriteRead);
        if (const auto error = reject(exchange.address)) {
            return std::unexpected(*error);
        }
        if (exchange.request.empty()) {
            return std::unexpected(countError(
                platform::PlatformError::BadArgument));
        }
        const Device& device = devices_.at(exchange.address);
        device.select(exchange.request.front());
        return platform::byteCount(device.copySelected(exchange.reply));
    }

private:
    /// Register map and register pointer of one device.
    // uses-cert: stamp GOLD 2848-E8C8-F161-4EA7
    class Device {
    public:
        /// Sets the bytes that a register returns.
        // uses-cert: stamp GOLD 3AD0-8499-E74B-9C6C
        void setRegister(std::uint8_t reg, std::vector<std::uint8_t> bytes)
        {
            registers_[reg] = std::move(bytes);
        }

        /// Stores the value after the first byte, and selects that register.
        /// A write of the register number alone only selects it.
        // uses-cert: stamp GOLD 276E-20BD-C6E5-0E64
        void store(std::span<const std::uint8_t> data)
        {
            select(data.front());
            if (data.size() > 1) {
                registers_[data.front()].assign(data.begin() + 1, data.end());
            }
        }

        /// Makes the register the one that the next read returns. Mutable,
        /// so that an exchange can select it while it stays a query.
        // uses-cert: stamp GOLD 0214-F6F6-3D74-B606
        void select(std::uint8_t reg) const noexcept { pointer_ = reg; }

        /// Copies the selected register into the buffer. A register that was
        /// never set reads as zeros. Returns the number of bytes copied.
        // uses-cert: stamp GOLD 0ABF-3C14-2569-0040
        [[nodiscard]] std::size_t copySelected(
            std::span<std::uint8_t> buffer) const
        {
            const auto found = registers_.find(pointer_);
            if (found == registers_.end()) {
                std::fill(buffer.begin(), buffer.end(), 0);
                return buffer.size();
            }
            const std::size_t count =
                std::min(buffer.size(), found->second.size());
            std::copy_n(found->second.begin(), count, buffer.begin());
            return count;
        }

    private:
        std::map<std::uint8_t, std::vector<std::uint8_t>> registers_;
        mutable std::uint8_t pointer_ = 0;
    };

    /// Appends the name of the call to the call log.
    // uses-cert: stamp GOLD BDA4-3D53-4557-F31C
    void logCall(const char* name) const { calls_.emplace_back(name); }

    /// Counts one failed call and returns the error it reports.
    // uses-cert: stamp GOLD C4B9-FCDA-F30F-F4BF
    [[nodiscard]] platform::PlatformError countError(
        platform::PlatformError error) const noexcept
    {
        ++errors_;
        return error;
    }

    /// Returns the forced error, or NACK when the device is absent, and
    /// counts it. Returns nothing when the call may go ahead.
    // uses-cert: stamp GOLD 50C0-92F5-AD93-17BF
    [[nodiscard]] std::optional<platform::PlatformError> reject(
        core::I2cAddress address) const noexcept
    {
        const std::optional<platform::PlatformError> forced =
            std::exchange(forced_, std::nullopt);
        if (forced) {
            return countError(*forced);
        }
        if (devices_.find(address) == devices_.end()) {
            return countError(platform::PlatformError::Nack);
        }
        return std::nullopt;
    }

    std::map<core::I2cAddress, Device> devices_;
    mutable std::optional<platform::PlatformError> forced_;
    mutable std::vector<std::string> calls_;
    mutable std::size_t errors_ = 0;
};

}  // namespace platform_test
