// uses-cert: stamp-file GOLD E835-2174-6DEA-72C4
/// @file
/// Bytes of the FM commands of the Si4684.
#pragma once

#include <cstdint>

#include "radio/antenna_capacitor.hpp"
#include "radio/fm_frequency.hpp"
#include "radio/si_command.hpp"
#include "radio/stc_ack.hpp"

namespace radio {

/// FM_TUNE_FREQ to a channel, with the antenna capacitor automatic.
[[nodiscard]] SiCommand fmTuneFreq(
    const FmFrequency& frequency,
    AntennaCapacitor capacitor = AntennaCapacitor::automatic()) noexcept;

/// FM_RSQ_STATUS: asks for the signal quality of the tuned channel.
[[nodiscard]] SiCommand fmRsqStatus(StcAck ack) noexcept;

}  // namespace radio
