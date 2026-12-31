// uses-cert: stamp-file GOLD 88E9-80DB-595D-CD8B
/// @file
/// The revision of the chip, from the eFuses.
#pragma once

#include "usb/usb_types.hpp"

namespace usb_shell {

/// Major and minor revision of the chip, as the eFuses give them.
[[nodiscard]] usb::ChipRevision chipRevision() noexcept;

}  // namespace usb_shell
