// uses-cert: stamp-file GOLD 35E8-6BC9-402E-B750
/// @file
/// Host stand-in for the part of esp_ota_ops.h that the recovery flash
/// adapter uses.
#pragma once

#include "esp_partition.h"

/// The partition the firmware runs from.
const esp_partition_t* esp_ota_get_running_partition();
