// uses-cert: stamp-file GOLD 53DF-450C-B6D7-D5CB
/// @file
/// Configuration of the MAX17048 on this board (batteria/02-analisi-
/// piano.md, 2.c). Values only, so that every number has one name.
#pragma once

#include "core/quantity.hpp"
#include "power/max17048_registers.hpp"
#include "power/power_thresholds_constants.hpp"

namespace power {

/// CONFIG: RCOMP 0x97, the value at power-on (p.12), kept because the cell
/// has no temperature sensor to compensate it; SLEEP, ALSC and ALRT 0; ATHD
/// = 32 - 10 % (p.12), the warning charge of the low battery.
constexpr GaugeWord kBoardConfigWord{0x9716};

/// Bits of CONFIG the board checks: all but ALRT, which the chip sets.
constexpr GaugeWord kConfigCheckedMask{0xFFDF};

/// VALRT: MIN 3300 mV (0xA5 x 20 mV), the cut voltage; MAX 4300 mV (0xD7 x
/// 20 mV), above a full cell (p.13).
constexpr GaugeWord kBoardVoltageAlertWord{0xA5D7};

/// VRESET/ID high byte: VRESET 2.52 V (63 x 40 mV), close to the 2.5 V the
/// datasheet gives for a battery that is not removed (p.13): the gauge
/// lives on BAT, so removing the cell resets it anyway; Dis 1 saves 0.5 uA
/// in hibernate (p.13), which kBoardHibernateWord turns off.
constexpr GaugeWord kBoardResetWord{0x7F00};

/// HIBRT: both thresholds 0, the gauge never hibernates. Benefit: VCELL and
/// SOC update every 250 ms instead of every 45 s. Cost: about 20 uA more
/// (23 uA active against 3-4 uA in hibernate, MAX17048 datasheet p.2),
/// about 0.5 mAh a day on the 3000 mAh cell.
constexpr GaugeWord kBoardHibernateWord{0x0000};

/// Lowest CRATE, in steps, that gives a time to empty or to full: below
/// 0.5 %/h (3 x 0.208) the estimate is days away and means nothing.
constexpr std::int32_t kRuntimeMinRateSteps = 3;

/// Longest time a runtime estimate may give, in seconds (7 days).
constexpr core::Delay<core::s> kRuntimeLongest{604800};

/// Seconds in one hour.
constexpr std::int64_t kSecondsPerHour = 3600;

/// Thousandths in one.
constexpr std::int64_t kMilli = 1000;

/// SOC steps in one percent (p.10).
constexpr std::int64_t kSocStepsPerPercent = 256;

/// Charge of a full cell.
constexpr core::Ratio<core::percent> kFullCharge{100};

static_assert(kCutCell.value() == ((kBoardVoltageAlertWord.value() >>
                                    kGaugeHighByteShift) *
                                   kVoltageAlertStepMv));

/// Rounds of the power task (one a second) between two configurations of a
/// gauge that refused one, and between two clears of its alerts: a cell
/// that stays below the VALRT minimum raises VL again at every round.
constexpr std::uint32_t kGaugeRestRounds = 60;

}  // namespace power
