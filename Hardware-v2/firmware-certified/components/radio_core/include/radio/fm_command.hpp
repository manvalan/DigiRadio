// uses-cert: stamp-file GOLD ECE6-6026-F546-6329
/// @file
/// Bytes of the FM commands of the Si4684.
#pragma once

#include <cstdint>

#include "radio/fm_frequency.hpp"
#include "radio/si_command.hpp"
#include "radio/stc_ack.hpp"

namespace radio {

/// FM_TUNE_FREQ to a channel, with the antenna capacitor automatic.
[[nodiscard]] SiCommand fmTuneFreq(const FmFrequency& frequency) noexcept;

/// FM_RSQ_STATUS: asks for the signal quality of the tuned channel.
[[nodiscard]] SiCommand fmRsqStatus(StcAck ack) noexcept;

}  // namespace radio
