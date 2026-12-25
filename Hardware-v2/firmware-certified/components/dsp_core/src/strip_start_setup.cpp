// uses-cert: stamp-file GOLD 48EF-39C2-5420-3F20
/// @file
/// The strips of the mixer as part of the DSP start-up.

#include "dsp/strip_start_setup.hpp"

#include "dsp/after_download.hpp"

namespace dsp {

// uses-cert: stamp GOLD D3C8-190E-522F-61F8
std::expected<void, DspError> StripStartSetup::apply()
{
    return mixer::applyStripDefaults(outputs_).and_then([this] {
        static_cast<void>(toslink_.afterDownload());
        return next_.apply();
    });
}

}  // namespace dsp
