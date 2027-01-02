// uses-cert: stamp-file GOLD BFC8-C3F5-A60F-71D8
/// @file
/// The revision of the chip, from the eFuses.
#include "usb_shell/chip_revision.hpp"

#include <cstdint>

#include "hal/efuse_hal.h"

namespace usb_shell {

// uses-cert: stamp GOLD 213E-F92C-15FF-4A33
usb::ChipRevision chipRevision() noexcept
{
    return {static_cast<std::uint8_t>(efuse_hal_get_major_chip_version()),
            static_cast<std::uint8_t>(efuse_hal_get_minor_chip_version())};
}

}  // namespace usb_shell
