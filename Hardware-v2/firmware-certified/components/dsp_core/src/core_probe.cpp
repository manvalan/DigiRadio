// uses-cert: stamp-file GOLD 50A5-9B74-60AE-60CF
/// @file
/// Core probe over the core status register.

#include "dsp/core_probe.hpp"

#include "dsp/chip_words.hpp"
#include "dsp/dsp_constants.hpp"
#include "dsp/healthy_read.hpp"

namespace dsp {

// uses-cert: stamp GOLD 5132-038F-86B0-8A0A
std::expected<CoreStatusWord, DspError> CoreProbe::check() const
{
    const RegisterRead read = registers_.read16(kRegCoreStatus);
    lastRead_ = wordOf<CoreStatusWord>(read);
    return verifyCoreRunning(read).transform(
        [&read] { return CoreStatusWord{*read}; });
}

}  // namespace dsp
