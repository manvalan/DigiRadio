// uses-cert: stamp-file GOLD 4D9F-E6CE-3450-0953
/// @file
/// Core probe over the core status register.

#include "dsp/core_probe.hpp"

#include "dsp/dsp_constants.hpp"
#include "dsp/healthy_read.hpp"

namespace dsp {

// uses-cert: stamp GOLD C7C9-1C11-C995-AA7D
std::expected<CoreStatusWord, DspError> CoreProbe::check() const
{
    const RegisterRead read = registers_.read16(kRegCoreStatus);
    return verifyCoreRunning(read).transform(
        [&read] { return CoreStatusWord{*read}; });
}

}  // namespace dsp
