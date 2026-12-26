// uses-cert: stamp-file GOLD 454D-4F8B-0F39-CA2B
/// @file
/// Whether this image carries the battery shutdown.
#pragma once

#include "composition/ship_mode_job.hpp"

namespace firmware {

/// Off: no image with the battery shutdown goes to a radio before it is
/// tried on a board, with Michele's yes (ship-mode-batteria.md). The trace
/// of a past shutdown is still shown in health.
constexpr composition::ShipModeSwitch kShipMode =
    composition::ShipModeSwitch::Off;

}  // namespace firmware
