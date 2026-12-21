// uses-cert: stamp-file GOLD A0A8-8B90-30E7-0A8E
/// @file
/// Bytes of the FM commands of the Si4684.
#pragma once

#include <cstdint>

#include "radio/fm_frequency.hpp"
#include "radio/si_command.hpp"

namespace radio {

/// FM_TUNE_FREQ to a channel, with the antenna capacitor automatic.
[[nodiscard]] SiCommand fmTuneFreq(const FmFrequency& frequency) noexcept;

/// What FM_RSQ_STATUS does with the latched STC interrupt.
enum class StcAck : std::uint8_t {
    /// Leave it latched: a plain read.
    Keep,
    /// Acknowledge it (STCACK).
    Clear,
};

/// FM_RSQ_STATUS: asks for the signal quality of the tuned channel.
[[nodiscard]] SiCommand fmRsqStatus(StcAck ack) noexcept;

}  // namespace radio
