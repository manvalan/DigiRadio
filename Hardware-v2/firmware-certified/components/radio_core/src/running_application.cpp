// uses-cert: stamp-file GOLD D541-18A1-8743-2F8A
/// @file
/// Proof that the application of a band runs on the chip.

#include "radio/running_application.hpp"

namespace radio {

// uses-cert: stamp GOLD 0A52-1CDA-E54D-2663
RunningApplication::RunningApplication(Band band) noexcept : band_(band) {}

// uses-cert: stamp GOLD 8D8E-986E-CD32-1486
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

// uses-cert: stamp GOLD 115F-F6AF-C2CA-78E4
Band RunningApplication::band() const noexcept
{
    return band_;
}

}  // namespace radio
