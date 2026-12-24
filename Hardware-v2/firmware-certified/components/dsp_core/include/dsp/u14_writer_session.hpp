// uses-cert: stamp-file GOLD 4541-4901-123C-0F23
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
// uses-cert: stamp GOLD E14D-0513-90A8-A2D7
class U14WriterSession {
public:
    /// All three must outlive the session.
    // uses-cert: stamp GOLD 09DB-98E6-4278-23AF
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
