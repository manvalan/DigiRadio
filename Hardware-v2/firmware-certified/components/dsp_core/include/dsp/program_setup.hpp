// uses-cert: stamp-file GOLD 3BA3-D955-7E48-EF03
/// @file
/// What a freshly downloaded program still needs before it may be heard.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"

namespace dsp {

/// The last part of the DSP start-up, run after each successful download
/// while the master volume is still silent. No command that raises the
/// volume is carried out before it succeeds.
// uses-cert: stamp GOLD DDCF-64AD-4B10-29D7
class IProgramSetup {
public:
    /// Setups are not destroyed through this interface's user.
    virtual ~IProgramSetup() = default;

    /// Completes the running program. A failure fails the whole start-up, so
    /// the output stays silent.
    [[nodiscard]] virtual std::expected<void, DspError> apply() = 0;
};

}  // namespace dsp
