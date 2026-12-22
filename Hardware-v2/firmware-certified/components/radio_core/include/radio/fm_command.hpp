// uses-cert: stamp-file GOLD 08B4-725D-2D0A-12B9
/// @file
/// Bytes of the FM commands of the Si4684.
#pragma once

#include <cstdint>

#include "radio/antenna_capacitor.hpp"
#include "radio/fm_frequency.hpp"
#include "radio/seek_types.hpp"
#include "radio/si_command.hpp"
#include "radio/stc_ack.hpp"

namespace radio {

/// FM_TUNE_FREQ to a channel, with the antenna capacitor automatic.
[[nodiscard]] SiCommand fmTuneFreq(
    const FmFrequency& frequency,
    AntennaCapacitor capacitor = AntennaCapacitor::automatic()) noexcept;

/// FM_RSQ_STATUS: asks for the signal quality of the tuned channel.
[[nodiscard]] SiCommand fmRsqStatus(StcAck ack) noexcept;

/// FM_SEEK_START in the way given, with the capacitor automatic.
[[nodiscard]] SiCommand fmSeekStart(SeekWay way, SeekWrap wrap) noexcept;

/// FM_RSQ_STATUS with CANCEL: stops a seek under way.
[[nodiscard]] SiCommand fmRsqCancel() noexcept;

}  // namespace radio
