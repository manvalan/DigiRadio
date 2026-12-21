// uses-cert: stamp-file GOLD 2A28-E157-D55D-86D8
/// @file
/// Translation of the board driver errors into the DSP causes.

#include "dsp/platform_errors.hpp"

namespace dsp {

// uses-cert: stamp GOLD 92BD-062F-F83C-77BF
DspError toDspError(platform::PlatformError error) noexcept
{
    if (error == platform::PlatformError::Timeout) {
        return DspError::Timeout;
    }
    if (error == platform::PlatformError::NotPowered) {
        return DspError::NotPowered;
    }
    return DspError::Spi;
}

// uses-cert: stamp GOLD 3C19-6F78-3A3B-B9FC
std::expected<void, DspError> toDspStatus(
    platform::PlatformStatus status) noexcept
{
    return status.transform_error(toDspError);
}

}  // namespace dsp
