// uses-cert: stamp-file GOLD 7783-7CF9-E9C1-6002
/// @file
/// Curves of the four-band compressor, loaded at run time: the tables of the
/// program v5 export are flat.
#pragma once

#include <expected>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/silent_section.hpp"
#include "dsp/sound_modes.hpp"

namespace dsp {

/// Writes the curve of the profile into every band of both channels and reads
/// every word back: Factory is the v1 curve, Bypass the flat tables of the
/// export. The first bus error, or a word that reads differently
/// (Unhealthy), ends it. It mutes nothing: the caller keeps the output
/// silent.
[[nodiscard]] std::expected<void, DspError> writeCurves(
    SafeloadWriter& writer, IAdauBus& bus, CompressorProfile profile);

/// Loads the curves of the running program under the source mute.
// uses-cert: stamp GOLD 8916-235D-5CE4-7881
class Compressor {
public:
    /// All three must outlive this object.
    // uses-cert: stamp GOLD 4038-D262-015B-DF35
    Compressor(SafeloadWriter& writer, IAdauBus& bus,
               SilentSection& silent) noexcept
        : writer_(writer), bus_(bus), silent_(silent) {}

    /// See writeCurves; a failure leaves the source muted.
    std::expected<void, DspError> load(CompressorProfile profile);

private:
    SafeloadWriter& writer_;
    IAdauBus& bus_;
    SilentSection& silent_;
};

}  // namespace dsp
