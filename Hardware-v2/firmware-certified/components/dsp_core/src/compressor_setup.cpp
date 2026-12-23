// uses-cert: stamp-file GOLD A0EE-45FF-11B5-5761
/// @file
/// The compressor curve as part of the DSP start-up.

#include "dsp/compressor_setup.hpp"

namespace dsp {

// uses-cert: stamp GOLD 99E3-D0E8-851C-2562
std::expected<void, DspError> CompressorSetup::apply()
{
    // Diagnosis image: the program keeps the curve of its export.
    return {};
}

}  // namespace dsp
