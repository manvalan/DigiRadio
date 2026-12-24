// uses-cert: stamp-file GOLD 5C0C-0E9B-2554-F8A8
/// @file
/// The compressor curve as part of the DSP start-up.

#include "dsp/compressor_setup.hpp"

#include "dsp/compressor.hpp"

namespace dsp {

// uses-cert: stamp GOLD 9F76-97A1-AC9C-1E75
std::expected<void, DspError> CompressorSetup::apply()
{
    return writeCurves(writer_, bus_, CompressorProfile::Factory);
}

}  // namespace dsp
