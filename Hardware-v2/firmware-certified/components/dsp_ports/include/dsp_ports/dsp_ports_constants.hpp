// uses-cert: stamp-file GOLD 2D85-22E3-D49C-3E7F
/// @file
/// Waits and fixed audio settings of the DSP adapters. Values only: no
/// function lives here.
#pragma once

#include <array>
#include <chrono>

#include "api/api_constants.hpp"
#include "api/audio_views.hpp"

namespace dsp_ports {

/// Longest wait for the DSP task to answer one command. Two of them, the
/// most one call needs, stay within the reply time of the HTTP ports.
constexpr std::chrono::milliseconds kCommandTimeout{900};

/// Equalizer of program v5 as the app sees it: the factory bands of the
/// legacy firmware, whose biquads v5 keeps. Band 0 is the fixed high pass,
/// which the app shows locked. Read only until micro-step 5.7 is composed.
constexpr std::array<api::EqBandView, api::kEqBandCount> kV5EqBands{{
    {0, 20, 1.414, true},
    {0, 100, 1, false},
    {0, 400, 1, false},
    {0, 1000, 1, false},
    {0, 3000, 1, false},
    {0, 8000, 1, false},
}};

/// Enhancement levels of program v5 as the app sees them, also read only.
constexpr api::EnhancementsView kV5Enhancements{0, 0};

}  // namespace dsp_ports
