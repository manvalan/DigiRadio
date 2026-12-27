// uses-cert: stamp-file GOLD FA1A-4CD2-9E03-00F4
/// @file
/// Values that the power tests use. The tests name every number here, so
/// that no literal other than 0, 1 and 2 appears in a test source.
#pragma once

#include "power/max17048.hpp"
#include <string_view>
#include <array>
#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"
#include "power/ship_mode.hpp"

namespace power_test {

/// ICHG code of 1024 mA, the highest the board allows.
constexpr std::uint8_t kExpectedMaxChargeCode = 16;
/// ICHG code of 1088 mA, one step above the highest allowed.
constexpr std::uint8_t kAboveMaxChargeCode = 17;
/// SYS_MIN code of 3.7 V.
constexpr std::uint8_t kExpectedSysMinCode = 7;
/// Highest charge current the board allows, in mA.
constexpr std::int32_t kExpectedMaxChargeMa = 1024;
/// One mA more than the board allows.
constexpr std::int32_t kAboveMaxChargeMa = 1025;
/// The chip default charge current, in mA.
constexpr std::int32_t kChipDefaultChargeMa = 2048;
/// One charge step, in mA.
constexpr std::int32_t kOneStepMa = 64;
/// One mA less than a charge step.
constexpr std::int32_t kBelowOneStepMa = 63;
/// REG04 byte after chip reset: 2048 mA.
constexpr std::uint8_t kResetChargeByte = 0x20;
/// REG07 byte after chip reset: watchdog 40 s.
constexpr std::uint8_t kResetTimerByte = 0x9D;
/// REG03 byte after chip reset: SYS_MIN 3.5 V.
constexpr std::uint8_t kResetConfigByte = 0x1A;
/// REG05 byte after chip reset: IPRECHG 128 mA, ITERM 256 mA.
constexpr std::uint8_t kResetTerminationByte = 0x13;
/// REG05 byte expected: IPRECHG 128 mA, ITERM 128 mA.
constexpr std::uint8_t kSafeTerminationByte = 0x11;
/// REG08 byte after chip reset: TREG 120 degrees Celsius.
constexpr std::uint8_t kResetThermalByte = 0x03;
/// REG08 byte expected: TREG 80 degrees Celsius.
constexpr std::uint8_t kSafeThermalByte = 0x01;
/// REG06 byte after chip reset: VREG 4.208 V, BATLOWV 3.0 V, VRECHG 100 mV.
constexpr std::uint8_t kResetVoltageByte = 0x5E;
/// REG06 byte expected: VREG 4.112 V, the other bits as after reset.
constexpr std::uint8_t kSafeVoltageByte = 0x46;
/// REG06 reset byte with VRECHG (bit 0) set too.
constexpr std::uint8_t kRechargeVoltageByte = 0x5F;
/// REG06 byte expected from it: VRECHG kept.
constexpr std::uint8_t kSafeRechargeVoltageByte = 0x47;
/// The charge voltage limit the board writes, in mV.
constexpr std::int32_t kExpectedLimitMv = 4112;
/// The charge voltage limit after a reset, in mV.
constexpr std::int32_t kResetLimitMv = 4208;
/// REG04 byte with EN_PUMPX set and the reset current.
constexpr std::uint8_t kPumpxChargeByte = 0xA0;
/// REG04 byte expected from the chip reset value: 1024 mA.
constexpr std::uint8_t kSafeChargeByte = 0x10;
/// REG04 byte expected with EN_PUMPX kept: 1024 mA.
constexpr std::uint8_t kSafePumpxChargeByte = 0x90;
/// REG07 byte expected: watchdog off, safety timer on at 8 h, other bits
/// as after reset.
constexpr std::uint8_t kSafeTimerByte = 0x8B;
/// REG03 byte expected: charge off, SYS_MIN 3.7 V, the rest as after reset.
constexpr std::uint8_t kSafeConfigByte = 0x0E;
/// REG03 byte expected once a fitted battery is charged.
constexpr std::uint8_t kChargingConfigByte = 0x1E;
/// REG03 byte with the reset values and the charge already off.
constexpr std::uint8_t kResetChargeOffConfigByte = 0x0A;
/// CHG_CONFIG of REG03, bit 4.
constexpr std::uint8_t kExpectedChargeEnableBit = 0x10;
/// REG0C byte of an expired watchdog.
constexpr std::uint8_t kWatchdogFaultByte = 0x80;
/// REG0C byte of a battery fault without watchdog expiry.
constexpr std::uint8_t kBatteryFaultByte = 0x08;
/// Address of REG14, the part information, bit 7 of which resets the chip.
constexpr std::uint8_t kExpectedPartRegister = 0x14;
/// REG14 byte after reset: PN 000 (bq25896), DEV_REV 10.
constexpr std::uint8_t kResetPartByte = 0x02;
/// REG14 byte of a BQ25896 with every bit outside PN[2:0] set.
constexpr std::uint8_t kOtherBitsPartByte = 0xC7;
/// REG14 byte with the lowest bit of PN[2:0] (bit 3) set.
constexpr std::uint8_t kLowPartByte = 0x0A;
/// REG14 byte with the middle bit of PN[2:0] (bit 4) set.
constexpr std::uint8_t kMiddlePartByte = 0x12;
/// REG14 byte with the highest bit of PN[2:0] (bit 5) set.
constexpr std::uint8_t kHighPartByte = 0x22;
/// Writes of a complete safe configuration.
constexpr std::size_t kSafeWriteCount = 8;
/// Writes up to the charge disable, the second one.
constexpr std::size_t kWritesUpToChargeOff = 2;
/// Writes up to the watchdog, the third one.
constexpr std::size_t kWritesUpToWatchdog = 3;
/// Ordinal of the VREG write, the first one of the charge profile.
constexpr std::size_t kVoltageWrite = 4;
/// Ordinal of the SYS_MIN write, the second one of the charge profile.
constexpr std::size_t kSysMinWrite = 5;

/// REG0B CHRG_STAT 00, every other bit clear: not charging.
constexpr std::uint8_t kStatusNotCharging = 0x00;
/// REG0B CHRG_STAT 01: pre-charge.
constexpr std::uint8_t kStatusPreCharge = 0x08;
/// REG0B CHRG_STAT 10: fast charging.
constexpr std::uint8_t kStatusFastCharge = 0x10;
/// REG0B CHRG_STAT 11: charge termination done.
constexpr std::uint8_t kStatusDone = 0x18;
/// REG0B with fast charging and PG_STAT set.
constexpr std::uint8_t kStatusFastPowerGood = 0x16;
/// REG0B with every bit set except CHRG_STAT and PG_STAT.
/// REG0B of an idle charger without input: only the bit that reads 1.
constexpr std::uint8_t kStatusIdleByte = 0x02;
/// REG0B as a bus stuck low gives it.
constexpr std::uint8_t kStatusStuckLowByte = 0x00;
constexpr std::uint8_t kStatusOtherBits = 0xE3;
/// REG0C byte with a fault in several fields.
constexpr std::uint8_t kMixedFaultByte = 0x5B;
/// VCELL raw value of 4000 mV (51200 steps of 78.125 uV).
constexpr std::uint8_t kVcellHighByte = 0xC8;
/// Low byte of the VCELL raw value of 4000 mV.
constexpr std::uint8_t kVcellLowByte = 0x00;
/// Cell voltage of the VCELL bytes above, in mV.
constexpr std::int32_t kExpectedCellMv = 4000;
/// Highest VCELL byte, to check that the conversion does not overflow.
constexpr std::uint8_t kVcellFullByte = 0xFF;
/// 65535 steps of 78.125 uV, truncated to mV.
constexpr std::int32_t kExpectedFullScaleMv = 5119;
/// SOC high byte: 50 whole percent.
constexpr std::uint8_t kSocHighByte = 0x32;
/// SOC low byte: 128/256 percent.
constexpr std::uint8_t kSocLowByte = 0x80;
/// 50.5 percent in 1/256 percent.
constexpr std::uint16_t kExpectedPercentTimes256 = 12928;
/// VERSION high byte of a MAX17048 (0x001x).
constexpr std::uint8_t kVersionHighByte = 0x00;
/// VERSION low byte of a MAX17048, revision 2.
constexpr std::uint8_t kVersionLowByte = 0x12;
/// VERSION low byte of another family (0x002x).
constexpr std::uint8_t kOtherVersionLowByte = 0x22;
/// HIBRT after chip reset: the gauge hibernates on its own.
constexpr std::uint16_t kResetHibernateWord = 0x8030;
/// HIBRT expected from the board: hibernate off.
constexpr std::uint16_t kExpectedHibernateWord = 0x0000;

/// REG0C bytes with a fault that forbids the charge: watchdog, thermal,
/// safety timer, battery and each NTC bit.
constexpr std::uint8_t kForbiddingFaultBytes[] = {0x80, 0x20, 0x30, 0x08,
                                                  0x01, 0x02, 0x04};
/// REG0C bytes that allow the charge: none, input fault and boost fault.
constexpr std::uint8_t kAllowedFaultBytes[] = {0x00, 0x10, 0x40};
/// One step of the millisecond clock.
constexpr core::Delay<core::ms> kTick{1};

/// The member of a round with nothing read.
constexpr std::string_view kUnreadPowerText =
    R"({"battery_fitted":"no","charge":"unknown","hold_reason":"none",)"
    R"("reapplied":0,"faults":null,"source":null,"soc":null,"cell_mv":null,)"
    R"("gauge":"unknown","battery":"unknown","analog_held":"no",)"
    R"("charge_limit_mv":null,"full_soc":null,"analog_auto":null,)"
    R"("listening":null,"idle_off_in_s":null,"last_off":null,"ship":null})";
/// A cell at 57 % and 3912 mV.
constexpr power::BatteryLevel kShownLevel{
    core::Voltage<core::mV>{3912}, power::StateOfCharge{57 * 256}};
/// The member of a battery fault with that cell, on the battery alone.
constexpr std::string_view kFaultedPowerText =
    R"({"battery_fitted":"yes","charge":"off","hold_reason":"fault",)"
    R"("reapplied":0,"faults":"0x08","source":"none","soc":57,"cell_mv":3912,)"
    R"("gauge":"present","battery":"unknown","analog_held":"no",)"
    R"("charge_limit_mv":null,"full_soc":null,"analog_auto":null,)"
    R"("listening":null,"idle_off_in_s":null,"last_off":null,"ship":null})";
/// The member of an unidentified charger with USB attached.
constexpr std::string_view kUnidentifiedPowerText =
    R"({"battery_fitted":"yes","charge":"unknown",)"
    R"("hold_reason":"not_identified","reapplied":0,"faults":"0x00",)"
    R"("source":"usb",)"
    R"("soc":null,"cell_mv":null,"gauge":"absent",)"
    R"("battery":"unknown","analog_held":"no",)"
    R"("charge_limit_mv":null,"full_soc":null,"analog_auto":null,)"
    R"("listening":null,"idle_off_in_s":null,"last_off":null,"ship":null})";
/// The charge members while the temperature holds the charge.
constexpr std::string_view kTemperatureHoldText =
    R"("charge":"off","hold_reason":"temperature")";
/// The preference member once a stored On is bound.
constexpr std::string_view kAutoOnText = R"("analog_auto":"on",)";
/// The preference member once a stored Off is bound.
constexpr std::string_view kAutoOffText = R"("analog_auto":"off",)";
/// The end of the card with a listening view bound: idle, switch-off in
/// 90 s, last stopped by a person.
constexpr std::string_view kIdleListeningText =
    R"("listening":"idle","idle_off_in_s":90,"last_off":"person","ship":null})";
/// Time left before the idle switch-off in the bound view.
constexpr core::Delay<core::ms> kIdleOffLeft{90500};
/// The end of the card when no switch-off is counting.
constexpr std::string_view kOffListeningText =
    R"("listening":"off","idle_off_in_s":null,)"
    R"("last_off":"battery_critical","ship":null})";
/// The battery members while a critical battery holds the analog off.
constexpr std::string_view kHeldBatteryText =
    R"("battery":"critical","analog_held":"yes")";
/// The battery members of a low battery.
constexpr std::string_view kLowBatteryText =
    R"("battery":"low","analog_held":"no")";


/// REG0B while charging fast from an adapter: VBUS_STAT 2, CHRG_STAT 10.
constexpr std::uint8_t kAdapterFastByte = 0x52;
/// REG0B when the charge is done, from an adapter.
constexpr std::uint8_t kAdapterDoneByte = 0x5A;
/// SOC of 91 %, in 1/256 %.
constexpr std::uint16_t kSoc91 = 91 * 256;
/// SOC of 45.5 %, half of 91 %.
constexpr std::uint16_t kSoc45AndHalf = 91 * 128;
/// SOC of 80 %, the lowest full charge.
constexpr std::uint16_t kSocLowestFull = 80 * 256;
/// SOC of 95 %, the highest full charge.
constexpr std::uint16_t kSocHighestFull = 95 * 256;
/// One step below 80 %.
constexpr std::uint16_t kSocBelowFull = 80 * 256 - 1;
/// One step above 95 %.
constexpr std::uint16_t kSocAboveFull = 95 * 256 + 1;
/// SOC high byte of 91 %.
constexpr std::uint8_t kSoc91HighByte = 0x5B;
/// What the app shows at half of the full charge.
constexpr std::int32_t kHalfOfFull = 50;
/// The power members once the limit and the full charge are known.
constexpr std::string_view kCeilingText =
    R"("charge_limit_mv":4112,"full_soc":91.0,)";
/// A full charge of 91.5 %, in 1/256 %.
constexpr std::uint16_t kSoc91AndHalf = 91 * 256 + 128;
/// The full charge member of 91.5 %.
constexpr std::string_view kFullTenthText = R"("full_soc":91.5,)";

/// A calibration word whose field is zero, other bits set.
constexpr std::uint32_t kCalOnlyOtherBits = 0xFFFFFC00;

/// A field of +1.5 degrees: magnitude 15 tenths, sign clear.
constexpr std::uint32_t kCalPlusOneAndHalf = 0x00F;

/// A field of -1.5 degrees: magnitude 15 tenths, sign set.
constexpr std::uint32_t kCalMinusOneAndHalf = 0x20F;

/// +1.5 degrees with the bits above the field set.
constexpr std::uint32_t kCalPlusOneAndHalfWithOtherBits = 0xABCDE40F;

/// The largest magnitude the field holds: 51.1 degrees.
constexpr std::uint32_t kCalLargest = 0x1FF;

/// A magnitude of exactly the plausible limit, 10 degrees.
constexpr std::uint32_t kCalAtTheLimit = 0x064;

/// 1.5 degrees in tenths.
constexpr std::int32_t kOneAndHalfDegree = 15;

/// REG09 of a trace before the shutdown: BATFET_DLY set.
constexpr std::uint8_t kShipBitsBefore = 0x08;
/// REG09 of a trace after it: BATFET_DLY and BATFET_DIS set.
constexpr std::uint8_t kShipBitsAfter = 0x28;
/// Time of a trace: 0x1234 s.
constexpr std::int64_t kTraceSeconds = 4660;
/// A time longer than a trace holds.
constexpr std::int64_t kTraceSecondsBeyond = 70000;
/// The stored bytes of the full trace of the tests: Storage, Retry,
/// Refused, the two REG09, Present, then 0x1234 low byte first.
constexpr power::ShutdownTraceBlob kFullTraceBlob{
    0x01, 0x05, 0x06, 0x08, 0x28, 0x01, 0x34, 0x12};
/// The places of a trace that hold an enum.
constexpr std::array<std::size_t, 4> kTraceEnumPlaces{0, 1, 2, 5};
/// At those places, the byte just past the last value of each enum.
constexpr std::array<std::uint8_t, 4> kTraceOnePastTheLast{2, 7, 8, 2};
/// A byte that names no value of any enum of the trace.
constexpr std::uint8_t kNoEnumByte = 0x7F;
/// A byte of an erased store.
constexpr std::uint8_t kErasedTraceByte = 0xFF;

/// Rounds that a store must survive without being written each time.
constexpr int kThousandRounds = 1000;
/// The most writes of the trace in one shutdown: before the charger, after
/// the cut and with the outcome.
constexpr long kTracesPerShutdown = 3;

/// REG09 with every bit but the shutdown ones set.
constexpr std::uint8_t kReg09OtherBits = 0xD7;
/// REG09 with every bit set.
constexpr std::uint8_t kReg09AllBits = 0xFF;
/// REG09 after a delayed cut: BATFET_DIS and BATFET_DLY set.
constexpr std::uint8_t kReg09Cut = 0x28;

/// The ship member of the full trace of kFullTraceBlob.
constexpr std::string_view kFullTraceShipText =
    R"("ship":{"last":"battery_shutdown_refused","reason":"storage",)"
    R"("state":"refused","step":"retry","reg09_before":"0x08",)"
    R"("reg09_after":"0x28","vbus":"usb","since_s":4660}})";

}  // namespace power_test
