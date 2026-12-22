// uses-cert: stamp-file GOLD CB7C-B442-7440-786C
/// @file
/// Putting the writer program into the DSP.
#pragma once

#include <expected>

#include "dsp/adau_boot.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/program_image.hpp"
#include "dsp/program_loader.hpp"

namespace dsp {

/// Resets the chip with SELFBOOT low and downloads the writer program into
/// its RAM. It is gone at the next reset, which the service does when it
/// takes the chip back.
// uses-cert: stamp GOLD D8DB-4D58-F4A9-E0CB
class U14WriterSession {
public:
    /// All three must outlive the session.
    // uses-cert: stamp GOLD A5AA-8ED2-9F13-C48C
    U14WriterSession(AdauBoot& boot, ProgramLoader& loader,
        const ProgramImage& writer) noexcept
        : boot_(boot), loader_(loader), writer_(writer) {}

    /// Succeeds only with the writer downloaded and the core running.
    [[nodiscard]] std::expected<void, DspError> open();

private:
    AdauBoot& boot_;
    ProgramLoader& loader_;
    const ProgramImage& writer_;
};

}  // namespace dsp
