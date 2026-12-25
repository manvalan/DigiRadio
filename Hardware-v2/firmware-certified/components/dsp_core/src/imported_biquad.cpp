// uses-cert: stamp-file GOLD B7E4-930A-85B2-6BBE
/// @file
/// From the text-book form to the convention of the program.

#include "dsp/imported_biquad.hpp"

namespace dsp {

// uses-cert: stamp GOLD AF43-C396-A98B-A896
Biquad programBiquad(const ImportedBiquad& imported)
{
    return {imported.b0, imported.b1, imported.b2, -imported.a1,
            -imported.a2};
}

// uses-cert: stamp GOLD 70CD-BF3E-09B1-D071
std::expected<BiquadCoeffs, CoeffError> importCoeffs(
    const ImportedBiquad& imported)
{
    return BiquadCoeffs::make(programBiquad(imported));
}

}  // namespace dsp
