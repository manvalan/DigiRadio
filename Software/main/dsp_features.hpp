/**
 * @file    dsp_features.hpp
 * @brief   v1 DSP features: settings in NVS, /api/dsp/features and
 *          /api/dsp/vu, night EQ kept over station recalls.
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

#include "audio/AudioService.hpp"
#include "core/IDsp.hpp"

namespace dsp_features {

/**
 * @brief    start — load the settings, apply them and serve the API.
 *
 * Nothing here adds DSP instructions: night mode rewrites the PEQ and the
 * compressor table, width and bass enhancer move the existing SPhat1 and
 * Bass Boost1 levels, the test tone uses Beep1, the VU reads the six
 * level meters already in the program.
 *
 * @dname    start
 * @param    audio  The AudioService (profile, enhancements), static.
 * @param    dsp    The ADAU1701 behind it, static.
 * @return   false if the task that keeps the night EQ could not be created.
 * @pubstate applies the stored settings and plugs GET/PUT
 *           /api/dsp/features and GET /api/dsp/vu into the web server.
 *
 * @author   Michele Bigi
 * @date     2026-12-10
 */
[[nodiscard]] bool start(audio::AudioService& audio, core::IDsp& dsp);

} // namespace dsp_features
