// uses-cert: stamp-file GOLD 58DB-262D-B4A4-F3AD
/// @file
/// Core probe over the core status register.

#include "dsp/core_probe.hpp"

#include "dsp/chip_words.hpp"
#include "dsp/dsp_constants.hpp"
#include "dsp/healthy_read.hpp"

namespace dsp {

// uses-cert: stamp GOLD 325D-29CC-9AF3-0BE3
std::expected<CoreStatusWord, DspError> CoreProbe::check() const
{
    const RegisterRead read = registers_.read16(kRegCoreStatus);
    lastRead_ = wordOf<CoreStatusWord>(read);
    return verifyCoreRunning(read).transform(
        [&read] { return CoreStatusWord{*read}; });
}

}  // namespace dsp
