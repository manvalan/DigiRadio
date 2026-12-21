// uses-cert: stamp-file GOLD 9D0F-3061-23C8-B312
/// @file
/// What a status query does with the tune-complete interrupt.
#pragma once

#include <cstdint>

namespace radio {

/// Whether a status read also clears the latched STC interrupt (STCACK).
enum class StcAck : std::uint8_t {
    /// Leave it latched: a plain read.
    Keep,
    /// Acknowledge it.
    Clear,
    /// The name the DAB side uses for Clear.
    Acknowledge = Clear,
};

}  // namespace radio
