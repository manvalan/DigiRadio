// uses-cert: stamp-file GOLD D113-DF47-2A86-3A70
/// @file
/// Wi-Fi and mDNS of the recovery image.
#pragma once

#include "boot_error.hpp"

namespace recovery_app {

/// Starts the station and the access point. The driver keeps nothing in NVS:
/// the settings of the production stay as they are.
BootResult startNetwork();

/// Answers on mDNS under the name of the recovery.
BootResult announceName();

}  // namespace recovery_app
