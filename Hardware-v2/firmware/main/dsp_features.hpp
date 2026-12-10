/**
 * @file    dsp_features.hpp
 * @brief   v2 DSP features: settings in NVS, web API, adaptive sound task.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * @author  Michele Bigi
 * @date    2026-12-10
 */
#pragma once

#include "adau1452/Adau1452Dsp.hpp"

namespace dsp_features {

/**
 * @brief    start — load the settings, serve them and run the DSP tick.
 *
 * @dname    start
 * @param    dsp  The v2 IDsp, static lifetime.
 * @return   false if the task could not be created.
 * @pubstate applies the stored settings, plugs GET/PUT /api/dsp/features
 *           and GET /api/dsp/vu into the web server, and starts the
 *           "dsp_features" task: adaptive sound every 100 ms, sleep timer
 *           fade over the last minute.
 *
 * @author   Michele Bigi
 * @date     2026-12-10
 */
[[nodiscard]] bool start(adau1452::Adau1452Dsp& dsp);

} // namespace dsp_features
