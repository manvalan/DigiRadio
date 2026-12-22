// uses-cert: stamp-file GOLD 2534-25A0-36F5-3D7A
/// @file
/// The compressor curve as part of the DSP start-up.

#include "dsp/compressor_setup.hpp"

#include "dsp/compressor.hpp"

namespace dsp {

// uses-cert: stamp GOLD 5853-35CB-F608-21BD
std::expected<void, DspError> CompressorSetup::apply()
{
    return writeCurves(writer_, bus_, CompressorProfile::Factory);
}

}  // namespace dsp
