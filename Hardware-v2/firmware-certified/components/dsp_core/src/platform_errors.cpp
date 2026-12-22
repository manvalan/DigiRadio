// uses-cert: stamp-file GOLD 4C4E-C3C4-1AF8-66DD
/// @file
/// Translation of the board driver errors into the DSP causes.

#include "dsp/platform_errors.hpp"

namespace dsp {

// uses-cert: stamp GOLD D675-0F6C-8064-EF16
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

// uses-cert: stamp GOLD 3C19-6F78-3A3B-B9FC
std::expected<void, DspError> toDspStatus(
    platform::PlatformStatus status) noexcept
{
    return status.transform_error(toDspError);
}

}  // namespace dsp
