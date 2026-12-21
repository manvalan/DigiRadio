// uses-cert: stamp-file GOLD 563D-5D74-D9EA-2756
/// @file
/// Bytes of the DAB commands of the Si4684, as the legacy driver sends them.
#pragma once

#include "radio/dab_channel.hpp"
#include "radio/si_command.hpp"

namespace radio {

/// DAB_TUNE_FREQ: tunes a channel of the installed frequency list.
[[nodiscard]] SiCommand dabTuneFreq(DabChannel channel) noexcept;

/// Whether a status read also clears the tune-complete interrupt.
enum class StcAck : std::uint8_t { Keep, Acknowledge };

/// DAB_DIGRAD_STATUS: asks for the signal quality of the tuned channel.
[[nodiscard]] SiCommand dabDigradStatus(StcAck ack) noexcept;

/// GET_DIGITAL_SERVICE_LIST: asks for the services of the ensemble.
[[nodiscard]] SiCommand getDigitalServiceList() noexcept;

}  // namespace radio
