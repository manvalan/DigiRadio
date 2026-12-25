// uses-cert: stamp-file GOLD 4344-7C8F-838E-CC45
/// @file
/// The dynamic bass boost of the program.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/enhance_level.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/silent_section.hpp"

namespace dsp {

/// Moves filter and curve of both channels between flat (level 0) and the
/// compiled ones (level 100), and its section in or out, under the source
/// mute.
// uses-cert: stamp GOLD E2FD-A5AA-89FF-9CE7
class BassBoost {
public:
    /// Uses both, which must outlive this object.
    // uses-cert: stamp GOLD 0C10-ECB2-AA1C-0540
    BassBoost(SafeloadWriter& writer, SilentSection& silent) noexcept
        : writer_(writer), silent_(silent) {}

    /// Makes the boost this deep; see SilentSection for failures.
    std::expected<void, DspError> set(EnhanceLevel level);

private:
    SafeloadWriter& writer_;
    SilentSection& silent_;
};

}  // namespace dsp
