// uses-cert: stamp-file GOLD 1963-C49F-0724-41DA
/// @file
/// What a freshly downloaded program still needs before it may be heard.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"

namespace dsp {

/// The last part of the DSP start-up, run after each successful download
/// while the master volume is still silent. No command that raises the
/// volume is carried out before it succeeds.
// uses-cert: stamp GOLD CCA3-7710-9BC4-8DA7
class IProgramSetup {
public:
    /// Setups are not destroyed through this interface's user.
    virtual ~IProgramSetup() = default;

    /// Completes the running program. A failure fails the whole start-up, so
    /// the output stays silent.
    [[nodiscard]] virtual std::expected<void, DspError> apply() = 0;
};

}  // namespace dsp
