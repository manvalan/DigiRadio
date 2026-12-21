// uses-cert: stamp-file GOLD 2F6A-314B-0147-2DA3
/// @file
/// Values that the power tests use. The tests name every number here, so
/// that no literal other than 0, 1 and 2 appears in a test source.
#pragma once

#include <cstddef>
#include <cstdint>

namespace power_test {

/// ICHG code of 1024 mA, the highest the board allows.
constexpr std::uint8_t kExpectedMaxChargeCode = 16;
/// SYS_MIN code of 3.7 V.
constexpr std::uint8_t kExpectedSysMinCode = 7;
/// Highest charge current the board allows, in mA.
constexpr std::uint32_t kExpectedMaxChargeMa = 1024;
/// One mA more than the board allows.
constexpr std::uint32_t kAboveMaxChargeMa = 1025;
/// The chip default charge current, in mA.
constexpr std::uint32_t kChipDefaultChargeMa = 2048;
/// One charge step, in mA.
constexpr std::uint32_t kOneStepMa = 64;
/// One mA less than a charge step.
constexpr std::uint32_t kBelowOneStepMa = 63;
/// REG04 byte after chip reset: 2048 mA.
constexpr std::uint8_t kResetChargeByte = 0x20;
/// REG07 byte after chip reset: watchdog 40 s.
constexpr std::uint8_t kResetTimerByte = 0x9D;
/// REG03 byte after chip reset: SYS_MIN 3.5 V.
constexpr std::uint8_t kResetConfigByte = 0x1A;
/// REG04 byte with EN_PUMPX set and the reset current.
constexpr std::uint8_t kPumpxChargeByte = 0xA0;
/// REG04 byte expected from the chip reset value: 1024 mA.
constexpr std::uint8_t kSafeChargeByte = 0x10;
/// REG04 byte expected with EN_PUMPX kept: 1024 mA.
constexpr std::uint8_t kSafePumpxChargeByte = 0x90;
/// REG07 byte expected: watchdog off, other bits as after reset.
constexpr std::uint8_t kSafeTimerByte = 0x8D;
/// REG03 byte expected: SYS_MIN 3.7 V, other bits as after reset.
constexpr std::uint8_t kSafeConfigByte = 0x1E;
/// REG0C byte of an expired watchdog.
constexpr std::uint8_t kWatchdogFaultByte = 0x80;
/// REG0C byte of a battery fault without watchdog expiry.
constexpr std::uint8_t kBatteryFaultByte = 0x08;
/// Writes of a complete safe configuration.
constexpr std::size_t kSafeWriteCount = 3;

}  // namespace power_test
