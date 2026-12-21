// uses-cert: stamp-file GOLD D4C5-27AE-30EF-D5E2
/// @file
/// Bytes of the FM commands of the Si4684.
#pragma once

#include "radio/fm_frequency.hpp"
#include "radio/si_command.hpp"

namespace radio {

/// FM_TUNE_FREQ to a channel, with the antenna capacitor automatic.
[[nodiscard]] SiCommand fmTuneFreq(const FmFrequency& frequency) noexcept;

}  // namespace radio
