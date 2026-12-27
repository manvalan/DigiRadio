// uses-cert: stamp-file GOLD 33A2-115A-252A-2CF0
/// @file
/// The smallest change of the bands of the profile, shared by the host tests
/// of the DSP task tick.
#pragma once

#include "dsp/sound_settings.hpp"
#include "eq_test_constants.hpp"

namespace dsp::test {

/// The reference band in the first stage of the profile.
// uses-cert: stamp GOLD FC71-1A85-DCB9-4DE6
inline dsp::ProfileBands oneBand()
{
    dsp::ProfileBands bands;
    bands.stages.front() = dsp::EqBandSetting::make(dsp::test::kRefCenterHz,
                                                    dsp::test::kRefQ,
                                                    dsp::test::kRefGainDb)
                               .value();
    return bands;
}

}  // namespace dsp::test
