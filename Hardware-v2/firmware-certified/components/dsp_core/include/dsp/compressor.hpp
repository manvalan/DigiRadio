// uses-cert: stamp-file GOLD F019-E4D1-C122-F75F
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

/// Loads the same curve into every band of both channels under the source
/// mute and reads every word back.
// uses-cert: stamp GOLD AF9B-6412-6F7A-0395
class Compressor {
public:
    /// All three must outlive this object.
    // uses-cert: stamp GOLD 4038-D262-015B-DF35
    Compressor(SafeloadWriter& writer, IAdauBus& bus,
               SilentSection& silent) noexcept
        : writer_(writer), bus_(bus), silent_(silent) {}

    /// Factory is the v1 curve, Bypass the flat tables of the export. A bus
    /// error, or a word that reads differently (Unhealthy), stops the load
    /// and leaves the source muted.
    std::expected<void, DspError> load(CompressorProfile profile);

private:
    SafeloadWriter& writer_;
    IAdauBus& bus_;
    SilentSection& silent_;
};

}  // namespace dsp
