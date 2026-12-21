// uses-cert: stamp-file GOLD 17BC-A921-E458-454D
/// @file
/// Bytes of the DAB commands of the Si4684, as the legacy driver sends them.
#pragma once

#include "radio/dab_channel.hpp"
#include "radio/si_command.hpp"

namespace radio {

/// DAB_TUNE_FREQ: tunes a channel of the installed frequency list.
[[nodiscard]] SiCommand dabTuneFreq(DabChannel channel) noexcept;

}  // namespace radio
