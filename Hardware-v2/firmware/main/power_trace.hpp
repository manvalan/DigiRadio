/**
 * @file    power_trace.hpp
 * @brief   I2S test image: the BQ25896 view of the supply (VBUS, VSYS,
 *          VBAT, status, faults) once a second during /api/i2s/run, kept in
 *          NVS so a reset half way still shows it at the next boot.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * @author  Michele Bigi
 * @date    2026-12-23
 */
#pragma once

#include <string>

namespace power_trace {

/** One reading now, as text (GET /api/power). */
[[nodiscard]] std::string now();

/** Starts the 1 s sampling task (after i2s_journal::begin). */
void begin();

/** The step now running, written with the minima. */
void step(const char* name);

/** Stops the task; the summary of the run (minima, faults seen). */
[[nodiscard]] std::string end();

/** What a reset left of the last run's trace; "" if nothing. */
[[nodiscard]] std::string previous();

} // namespace power_trace
