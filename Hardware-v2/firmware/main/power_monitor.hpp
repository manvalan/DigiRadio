/**
 * @file    power_monitor.hpp
 * @brief   Battery and charger status over I2C (MAX17048, BQ25896).
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * @author  Michele Bigi
 * @date    2026-10-31
 */
#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace power_monitor {

/**
 * @brief    limitCharging — set the BQ25896 charge current right away.
 *
 * @dname    limitCharging
 * @return   n/a
 * @pubstate turns the charger's I2C watchdog off and writes
 *           CONFIG_DIGIRADIO_CHARGE_CURRENT_MA. Called at the start of the
 *           boot, before the 2048 mA default can charge for long; the
 *           power task checks it again at every poll.
 *
 * @author   Michele Bigi
 * @date     2026-12-10
 */
void limitCharging();

/**
 * @brief    chargerThermalRegulation — BQ25896 REG0E bit 7 (THERM_STAT).
 *
 * @dname    chargerThermalRegulation
 * @return   1 when the charger is limiting itself because it is too hot,
 *           0 when not, -1 when the register cannot be read. Read only.
 *
 * @author   Michele Bigi
 * @date     2026-12-22
 */
[[nodiscard]] int chargerThermalRegulation();

/** REG0B..REG12 of the BQ25896 (8 bytes) after a one-shot ADC run. */
using ChargerAdcRegs = std::array<std::uint8_t, 8>;

/**
 * @brief    chargerAdcSnapshot — one BQ25896 ADC conversion, then REG0B
 *           (status), REG0C (faults latched since the last read), REG0D,
 *           REG0E (THERM_STAT, BATV), REG0F (SYSV), REG10 (TS), REG11
 *           (VBUS_GD, VBUSV), REG12 (ICHGR).
 *
 * @dname    chargerAdcSnapshot
 * @param    regs  The 8 registers, REG0B first.
 * @return   false when the chip does not answer.
 * @pubstate the only write is REG02 bit 7 CONV_START (one shot, cleared by
 *           the chip at the end, ds 9.2.8), the other REG02 bits written
 *           back as read; nothing about charging. With CONV_RATE = 1 the
 *           ADC already runs every second and nothing is written.
 *
 * @author   Michele Bigi
 * @date     2026-12-23
 */
[[nodiscard]] bool chargerAdcSnapshot(ChargerAdcRegs& regs);

/**
 * @brief    start — poll both chips in a low priority task.
 *
 * @dname    start
 * @return   true when the task runs.
 * @pubstate polling is the baseline; the alert line only makes a poll happen
 *           sooner, and clears the fuel gauge's latched alert.
 *
 * @author   Michele Bigi
 * @date     2026-10-31
 */
[[nodiscard]] bool start();

/**
 * @brief    systemJsonWithPower — the "system" object of GET /api/health,
 *           with a "power" member added.
 *
 * @dname    systemJsonWithPower
 * @return   JSON text.
 * @pubstate reads the last polled values.
 *
 * @author   Michele Bigi
 * @date     2026-10-31
 */
[[nodiscard]] std::string systemJsonWithPower();

/** Last polled values, plus a live read of two charger settings. */
struct Snapshot {
    bool valid;
    std::uint16_t millivolts;
    std::uint8_t percent;
    std::uint8_t chargerStatus;
    std::uint8_t chargerFault;
    bool settingsRead;
    std::uint8_t reg04;  ///< ICHG, 64 mA steps
    std::uint8_t reg07;  ///< WATCHDOG bits [5:4]
};

/**
 * @brief    snapshot — values for GET /api/diag.
 *
 * @dname    snapshot
 * @return   the last poll and a fresh read of BQ25896 REG04/REG07.
 * @pubstate reads the charger over I2C (the bus driver serialises it).
 *
 * @author   Michele Bigi
 * @date     2026-12-20
 */
[[nodiscard]] Snapshot snapshot();

} // namespace power_monitor
