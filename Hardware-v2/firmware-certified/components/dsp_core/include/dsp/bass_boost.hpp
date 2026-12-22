// uses-cert: stamp-file GOLD A66D-76C5-A44D-59B1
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
// uses-cert: stamp GOLD B05D-693F-14A8-8B4B
class BassBoost {
public:
    /// Uses both, which must outlive this object.
    // uses-cert: stamp GOLD 53FF-2EC0-697F-B9D5
    BassBoost(SafeloadWriter& writer, SilentSection& silent) noexcept
        : writer_(writer), silent_(silent) {}

    /// Makes the boost this deep; see SilentSection for failures.
    std::expected<void, DspError> set(EnhanceLevel level);

private:
    SafeloadWriter& writer_;
    SilentSection& silent_;
};

}  // namespace dsp
