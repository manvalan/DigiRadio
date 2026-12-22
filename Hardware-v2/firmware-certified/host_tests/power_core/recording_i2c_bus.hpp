// uses-cert: stamp-file GOLD F642-A7DC-4F69-B092
/// @file
/// Test double that records the register writes and injects the faults of a
/// charger: a refused write, a write that does not stick, a refused read and
/// a watchdog that expires.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "fake_i2c_bus.hpp"
#include "platform/board_constants.hpp"
#include "platform/i2c_bus.hpp"
#include "power/bq25896_registers.hpp"
#include "power_core_test_constants.hpp"

namespace power_test {

/// One register write that reached the bus.
// uses-cert: stamp GOLD 2D78-3628-675F-E645
struct RegisterWrite {
    /// Register number.
    std::uint8_t reg;
    /// Byte sent to the register.
    std::uint8_t value;
};

/// Faults to inject, each on one register; empty means no fault.
// uses-cert: stamp GOLD 0EE5-3305-E692-EEF7
struct BusFaults {
    /// Writes to this register are refused with Nack.
    std::optional<std::uint8_t> refusedWrite{};
    /// Writes to this register are acknowledged but change nothing.
    std::optional<std::uint8_t> stuckWrite{};
    /// Reads of this register fail with readError.
    std::optional<std::uint8_t> refusedRead{};
    /// After a write to this register the charge current returns to its
    /// reset value, as when the watchdog expires.
    std::optional<std::uint8_t> expiryAfterWrite{};
    /// After a write to this register CHG_CONFIG alone is set again, and
    /// the charge current keeps what was written.
    std::optional<std::uint8_t> chargeBackAfterWrite{};
    /// The next read of REG0C answers with this byte, as the fault latched
    /// since the previous read; later reads give the register.
    std::optional<std::uint8_t> latchedFault{};
    /// Error that a refused read reports.
    platform::PlatformError readError = platform::PlatformError::Nack;
};

/// Charger on a fake bus, holding its reset registers.
// uses-cert: stamp GOLD A73E-91CE-52D2-B5C2
class RecordingI2cBus final : public platform::II2cBus {
public:
    /// Adds a charger with its reset values.
    // uses-cert: stamp GOLD 2C2D-DA9F-CC21-F7D1
    RecordingI2cBus()
    {
        setByte(power::kRegChargeCurrent, kResetChargeByte);
        setByte(power::kRegTimerControl, kResetTimerByte);
        setByte(power::kRegPowerOnConfig, kResetConfigByte);
    }

    /// Sets the byte that a charger register holds.
    // uses-cert: stamp GOLD 0087-E139-DF6B-7094
    void setByte(std::uint8_t reg, std::uint8_t value)
    {
        inner_.setRegister(platform::kAddrBq25896, reg, {value});
    }

    /// Byte that a charger register holds now.
    // uses-cert: stamp GOLD 0C4B-5C96-5B35-7E68
    [[nodiscard]] std::uint8_t byteAt(std::uint8_t reg)
    {
        const std::uint8_t request[] = {reg};
        std::uint8_t reply[] = {0};
        (void)inner_.writeRead(platform::I2cExchange{
            platform::kAddrBq25896, request, reply, {0}});
        return reply[0];
    }

    /// Sets the bytes of a register of any device, adding the device.
    // uses-cert: stamp GOLD BCC5-B772-7CD5-85CC
    void setBytes(std::uint8_t address, std::uint8_t reg,
                  std::vector<std::uint8_t> bytes)
    {
        inner_.setRegister(address, reg, std::move(bytes));
    }

    /// Selects the faults of the next calls.
    // uses-cert: stamp GOLD 6DB4-3173-4A3C-BF4D
    void inject(const BusFaults& faults) { faults_ = faults; }

    /// Writes that reached the bus, oldest first.
    // uses-cert: stamp GOLD F47A-7915-9B63-C6BB
    [[nodiscard]] const std::vector<RegisterWrite>& writes() const noexcept
    {
        return writes_;
    }

    /// Registers read, oldest first.
    // uses-cert: stamp GOLD 6BD4-5047-366B-47AE
    [[nodiscard]] const std::vector<std::uint8_t>& reads() const noexcept
    {
        return reads_;
    }

    /// The write with this ordinal, counted from 1, is refused with Nack;
    /// 0 refuses none.
    std::size_t refusedWriteNumber{0};

    /// Passes the probe to the fake.
    // uses-cert: stamp GOLD 628C-94B0-7159-4637
    [[nodiscard]] platform::PlatformStatus probe(
        std::uint8_t address, platform::I2cTiming timing) override
    {
        return inner_.probe(address, timing);
    }

    /// Records a two-byte register write and applies the faults.
    // uses-cert: stamp GOLD D355-7C2A-8F17-4BA6
    [[nodiscard]] platform::PlatformStatus write(
        std::uint8_t address, std::span<const std::uint8_t> data,
        platform::I2cTiming timing) override
    {
        writes_.push_back({data.front(), data.back()});
        if (faults_.refusedWrite == data.front() ||
            refusedWriteNumber == writes_.size()) {
            return std::unexpected(platform::PlatformError::Nack);
        }
        if (faults_.stuckWrite == data.front()) {
            return {};
        }
        return store({address, data, timing});
    }

    /// Passes the read to the fake.
    // uses-cert: stamp GOLD D8CB-D64D-320B-7821
    [[nodiscard]] platform::PlatformResult<std::size_t> read(
        std::uint8_t address, std::span<std::uint8_t> buffer,
        platform::I2cTiming timing) override
    {
        return inner_.read(address, buffer, timing);
    }

    /// Logs the register and passes the exchange to the fake, unless the
    /// register is refused or a latched fault answers it.
    // uses-cert: stamp GOLD AA9D-0EBA-3829-D37B
    [[nodiscard]] platform::PlatformResult<std::size_t> writeRead(
        const platform::I2cExchange& exchange) override
    {
        reads_.push_back(exchange.request.front());
        if (faults_.refusedRead == exchange.request.front()) {
            return std::unexpected(faults_.readError);
        }
        if (exchange.request.front() == power::kRegFault &&
            faults_.latchedFault) {
            exchange.reply.front() = *faults_.latchedFault;
            faults_.latchedFault.reset();
            return exchange.reply.size();
        }
        return inner_.writeRead(exchange);
    }

private:
    /// Arguments of a write that reaches the charger.
    // uses-cert: stamp GOLD FE50-BE4C-50B9-5CD9
    struct Frame {
        /// Address of the device.
        std::uint8_t address;
        /// Register number and byte.
        std::span<const std::uint8_t> data;
        /// Time limit of the transfer.
        platform::I2cTiming timing;
    };

    /// Stores the byte, then resets the charge current or sets CHG_CONFIG
    /// when a fault asks for it.
    // uses-cert: stamp GOLD 88EE-EEC5-0AAD-D2A9
    [[nodiscard]] platform::PlatformStatus store(const Frame& frame)
    {
        const auto status =
            inner_.write(frame.address, frame.data, frame.timing);
        if (faults_.expiryAfterWrite == frame.data.front()) {
            setByte(power::kRegChargeCurrent, kResetChargeByte);
        }
        if (faults_.chargeBackAfterWrite == frame.data.front()) {
            setByte(power::kRegPowerOnConfig,
                    byteAt(power::kRegPowerOnConfig)
                        | kExpectedChargeEnableBit);
        }
        return status;
    }

    platform_test::FakeI2cBus inner_;
    std::vector<RegisterWrite> writes_;
    std::vector<std::uint8_t> reads_;
    BusFaults faults_;
};

}  // namespace power_test
