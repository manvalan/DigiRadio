// uses-cert: stamp-file GOLD 4913-A919-C676-506A
/// @file
/// The compressor curve as part of the DSP start-up.
#pragma once

#include <expected>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/program_setup.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp {

/// Loads the v1 curve into the downloaded program, whose own tables are flat,
/// and reads it back. It touches no mute and no volume.
// uses-cert: stamp GOLD 7741-9EF0-30A0-1431
class CompressorSetup final : public IProgramSetup {
public:
    /// The bus and the delay must outlive this object.
    // uses-cert: stamp GOLD 8E63-B038-8CAE-B775
    CompressorSetup(IAdauBus& bus, IDspDelay& delay) noexcept
        : bus_(bus), writer_(bus, delay) {}

    /// See writeCurves.
    [[nodiscard]] std::expected<void, DspError> apply() override;

private:
    IAdauBus& bus_;
    SafeloadWriter writer_;
};

}  // namespace dsp
