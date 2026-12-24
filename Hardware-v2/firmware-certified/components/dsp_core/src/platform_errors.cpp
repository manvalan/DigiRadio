// uses-cert: stamp-file GOLD 7161-D10B-3E13-B986
/// @file
/// Translation of the board driver errors into the DSP causes.

#include "dsp/platform_errors.hpp"

namespace dsp {

// uses-cert: stamp GOLD F3D9-1A08-6BE1-B44D
DspError toDspError(platform::PlatformError error) noexcept
{
    if (error == platform::PlatformError::Timeout) {
        return DspError::Timeout;
    }
    if (error == platform::PlatformError::NotPowered) {
        return DspError::NotPowered;
    }
    // WriteProtected belongs to the flash drivers and cannot reach the DSP
    // bus; like any other unexpected bus failure it counts as Spi.
    return DspError::Spi;
}

// uses-cert: stamp GOLD ACEB-20C0-919F-3C68
std::expected<void, DspError> toDspStatus(
    platform::PlatformStatus status) noexcept
{
    return status.transform_error(toDspError);
}

}  // namespace dsp
