// uses-cert: stamp-file GOLD B351-73FB-3A97-2DE3
/// @file
/// Proof that the application of a band runs on the chip.

#include "radio/running_application.hpp"

namespace radio {

// uses-cert: stamp GOLD DFF0-1FDD-ACCD-A23B
RunningApplication::RunningApplication(Band band) noexcept : band_(band) {}

// uses-cert: stamp GOLD 1EF0-1D79-1214-E417
RadioResult<RunningApplication> RunningApplication::from(SysImage reported,
                                                         Band wanted) noexcept
{
    const SysImage expected = wanted == Band::Fm ? SysImage::FmApplication
                                                 : SysImage::DabApplication;
    if (reported == expected) {
        return RunningApplication{wanted};
    }
    return std::unexpected(reported == SysImage::Bootloader
                               ? RadioError::NotBooted
                               : RadioError::WrongBand);
}

// uses-cert: stamp GOLD 6343-9F1F-B7C3-A864
Band RunningApplication::band() const noexcept
{
    return band_;
}

}  // namespace radio
