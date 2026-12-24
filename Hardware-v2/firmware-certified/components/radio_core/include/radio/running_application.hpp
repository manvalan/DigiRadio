// uses-cert: stamp-file GOLD EBFA-9164-53F1-FA9C
/// @file
/// Proof that the application of a band runs on the chip.
#pragma once

#include <cstdint>

#include "radio/band.hpp"
#include "radio/radio_error.hpp"

namespace radio {

/// IMAGE field of GET_SYS_STATE: which firmware runs.
enum class SysImage : std::uint8_t {
    /// The ROM bootloader.
    Bootloader = 0,
    /// The FM application.
    FmApplication = 1,
    /// The DAB application.
    DabApplication = 2,
};

/// Exists only when the chip reported the application that was wanted.
// uses-cert: stamp GOLD 161A-B6A0-EA44-6030
class RunningApplication {
public:
    /// NotBooted when the bootloader still runs, WrongBand for any image
    /// other than the application of the wanted band.
    [[nodiscard]] static RadioResult<RunningApplication> from(
        SysImage reported, Band wanted) noexcept;

    /// Band of the application.
    [[nodiscard]] Band band() const noexcept;

private:
    explicit RunningApplication(Band band) noexcept;

    Band band_;
};

}  // namespace radio
