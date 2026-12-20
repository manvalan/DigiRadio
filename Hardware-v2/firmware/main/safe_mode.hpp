/**
 * @file    safe_mode.hpp
 * @brief   Bring-up image for a new v2 board: Wi-Fi and OTA, analog side off.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * @author  Michele Bigi
 * @date    2026-12-19
 */
#pragma once

namespace safe_mode {

/**
 * @brief    run — keep 3V3_AUDIO off, limit charging, serve Wi-Fi and OTA.
 *
 * @dname    run
 * @pubstate holds ENABLE_ANALOG low, starts the access point and the web
 *           server; never returns an error and never halts.
 */
void run();

} // namespace safe_mode
