// uses-cert: stamp-file GOLD 02C0-8160-C5DD-3292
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
/// compiled ones (level 100), under the source mute.
// uses-cert: stamp GOLD B6BA-A8B9-607D-0BFE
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
