// uses-cert: stamp-file GOLD D878-64ED-105D-64E2
/// @file
/// The compressor curve as part of the DSP start-up. DIAGNOSIS IMAGE ONLY:
/// the flat tables of the export are written instead of the v1 curve.

#include "dsp/compressor_setup.hpp"

#include "dsp/compressor.hpp"

namespace dsp {

// uses-cert: stamp GOLD 1D6F-B852-848F-AECF
std::expected<void, DspError> CompressorSetup::apply()
{
    return writeCurves(writer_, bus_, CompressorProfile::Bypass);
}

}  // namespace dsp
