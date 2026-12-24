// uses-cert: stamp-file GOLD 7039-8E1F-AFCD-3A1E
/// @file
/// Test double that records the register writes and injects the faults of a
/// charger: a refused write, a write that does not stick, a refused read and
/// a watchdog that expires. It can also drop bits of REG02 at once, as a
/// conversion that ends before the read back does with CONV_START.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "fake_i2c_bus.hpp"
#include "measurement_test_constants.hpp"
#include "platform/board_constants.hpp"
#include "platform/byte_count.hpp"
#include "platform/i2c_bus.hpp"
#include "power/bq25896_registers.hpp"
#include "power_core_test_constants.hpp"

namespace power_test {

/// One register write that reached the bus.
// uses-cert: stamp GOLD 779D-B022-6A49-3A3B
struct RegisterWrite {
    /// Register number.
    power::ChargerRegister reg;
    /// Byte sent to the register.
    std::uint8_t value;
};

/// Faults to inject, each on one register; empty means no fault.
// uses-cert: stamp GOLD E3A4-58B2-3734-C62A
struct BusFaults {
    /// Writes to this register are refused with Nack.
    std::optional<power::ChargerRegister> refusedWrite{};
    /// Writes to this register are acknowledged but change nothing.
    std::optional<power::ChargerRegister> stuckWrite{};
    /// Reads of this register fail with readError.
    std::optional<power::ChargerRegister> refusedRead{};
    /// After a write to this register the charge current returns to its
    /// reset value, as when the watchdog expires.
    std::optional<power::ChargerRegister> expiryAfterWrite{};
    /// After a write to this register CHG_CONFIG alone is set again, and
    /// the charge current keeps what was written.
    std::optional<power::ChargerRegister> chargeBackAfterWrite{};
    /// The next read of REG0C answers with this byte, as the fault latched
    /// since the previous read; later reads give the register.
    std::optional<std::uint8_t> latchedFault{};
    /// Error that a refused read reports.
    platform::PlatformError readError = platform::PlatformError::Nack;
};

/// Charger on a fake bus, holding its reset registers.
// uses-cert: stamp GOLD D0D8-E1D2-8F08-9D77
class RecordingI2cBus final : public platform::II2cBus {
public:
    /// Adds a charger with its reset values.
    // uses-cert: stamp GOLD 9DC0-BA5D-54C3-2796
    RecordingI2cBus()
    {
        setByte(power::kRegChargeCurrent, kResetChargeByte);
        setByte(power::kRegTimerControl, kResetTimerByte);
        setByte(power::kRegPowerOnConfig, kResetConfigByte);
        setByte(power::kRegChargeTermination, kResetTerminationByte);
        setByte(power::kRegThermalControl, kResetThermalByte);
        setByte(power::kRegChargeVoltage, kResetVoltageByte);
        setByte(power::kRegStatus, kStatusIdleByte);
        setByte(power::kRegAdcControl, kAdcControlResetByte);
        setByte(power::ChargerRegister{kExpectedPartRegister},
                kResetPartByte);
    }

    /// Sets the byte that a charger register holds.
    // uses-cert: stamp GOLD 01AC-ED71-255C-9785
    void setByte(power::ChargerRegister reg, std::uint8_t value)
    {
        inner_.setRegister(platform::kAddrBq25896, reg.value(), {value});
    }

    /// Byte that a charger register holds now.
    // uses-cert: stamp GOLD 6C52-6C14-BD79-8D2F
    [[nodiscard]] std::uint8_t byteAt(power::ChargerRegister reg)
    {
        const std::uint8_t request[] = {reg.value()};
        std::uint8_t reply[] = {0};
        (void)inner_.writeRead(platform::I2cExchange{
            platform::kAddrBq25896, request, reply,
            platform::kI2cDefaultTimeout});
        return reply[0];
    }

    /// Sets the bytes of a register of any device, adding the device.
    // uses-cert: stamp GOLD 6BEF-FC78-9BFA-05B5
    void setBytes(core::I2cAddress address, std::uint8_t reg,
                  std::vector<std::uint8_t> bytes)
    {
        inner_.setRegister(address, reg, std::move(bytes));
    }

    /// Selects the faults of the next calls.
    // uses-cert: stamp GOLD 0442-7A9F-C408-14FD
    void inject(const BusFaults& faults) { faults_ = faults; }

    /// Writes that reached the bus, oldest first.
    // uses-cert: stamp GOLD 24CA-B21E-CC29-E74F
    [[nodiscard]] const std::vector<RegisterWrite>& writes() const noexcept
    {
        return writes_;
    }

    /// Registers read, oldest first.
    // uses-cert: stamp GOLD 2744-012C-EB92-C278
    [[nodiscard]] const std::vector<power::ChargerRegister>& reads()
        const noexcept
    {
        return reads_;
    }

    /// The write with this ordinal, counted from 1, is refused with Nack;
    /// 0 refuses none.
    std::size_t refusedWriteNumber{0};

    /// Bits of REG02 that the chip clears right after a write of it.
    std::uint8_t clearedAdcControlBits{0};

    /// Passes the probe to the fake.
    // uses-cert: stamp GOLD 5DA8-CE3B-4D9E-EF1C
    [[nodiscard]] platform::PlatformStatus probe(
        core::I2cAddress address, platform::I2cTimeout timeout) override
    {
        return inner_.probe(address, timeout);
    }

    /// Records a two-byte register write and applies the faults.
    // uses-cert: stamp GOLD B3B8-8C42-0245-B631
    [[nodiscard]] platform::PlatformStatus write(
        core::I2cAddress address, std::span<const std::uint8_t> data,
        platform::I2cTimeout timeout) override
    {
        const power::ChargerRegister reg{data.front()};
        writes_.push_back({reg, data.back()});
        if (faults_.refusedWrite == reg ||
            refusedWriteNumber == writes_.size()) {
            return std::unexpected(platform::PlatformError::Nack);
        }
        if (faults_.stuckWrite == reg) {
            return {};
        }
        return store({address, data, timeout});
    }

    /// Passes the read to the fake.
    // uses-cert: stamp GOLD D745-EFDE-A95D-055D
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> read(
        core::I2cAddress address, std::span<std::uint8_t> buffer,
        platform::I2cTimeout timeout) override
    {
        return inner_.read(address, buffer, timeout);
    }

    /// Logs the register and passes the exchange to the fake, unless the
    /// register is refused or a latched fault answers it.
    // uses-cert: stamp GOLD 7D8F-CABE-0DEC-9D49
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> writeRead(
        const platform::I2cExchange& exchange) override
    {
        const power::ChargerRegister reg{exchange.request.front()};
        reads_.push_back(reg);
        if (faults_.refusedRead == reg) {
            return std::unexpected(faults_.readError);
        }
        if (reg == power::kRegFault &&
            faults_.latchedFault) {
            exchange.reply.front() = *faults_.latchedFault;
            faults_.latchedFault.reset();
            return platform::byteCount(exchange.reply.size());
        }
        return inner_.writeRead(exchange);
    }

private:
    /// Arguments of a write that reaches the charger.
    // uses-cert: stamp GOLD 7ABA-C741-2562-4827
    struct Frame {
        /// Address of the device.
        core::I2cAddress address;
        /// Register number and byte.
        std::span<const std::uint8_t> data;
        /// Time limit of the transfer.
        platform::I2cTimeout timeout;
    };

    /// Stores the byte, then resets the charge current or sets CHG_CONFIG
    /// when a fault asks for it, and drops the bits of REG02 to clear.
    // uses-cert: stamp GOLD 458B-BC27-A09D-E8CF
    [[nodiscard]] platform::PlatformStatus store(const Frame& frame)
    {
        const auto status =
            inner_.write(frame.address, frame.data, frame.timeout);
        if (faults_.expiryAfterWrite ==
            power::ChargerRegister{frame.data.front()}) {
            setByte(power::kRegChargeCurrent, kResetChargeByte);
        }
        if (faults_.chargeBackAfterWrite ==
            power::ChargerRegister{frame.data.front()}) {
            setByte(power::kRegPowerOnConfig,
                    byteAt(power::kRegPowerOnConfig)
                        | kExpectedChargeEnableBit);
        }
        if (power::ChargerRegister{frame.data.front()} ==
            power::kRegAdcControl) {
            setByte(power::kRegAdcControl,
                    byteAt(power::kRegAdcControl)
                        & ~clearedAdcControlBits);
        }
        return status;
    }

    platform_test::FakeI2cBus inner_;
    std::vector<RegisterWrite> writes_;
    std::vector<power::ChargerRegister> reads_;
    BusFaults faults_;
};

}  // namespace power_test
