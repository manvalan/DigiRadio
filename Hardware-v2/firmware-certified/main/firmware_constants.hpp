// uses-cert: stamp-file GOLD 219A-AEF0-4B3A-4A53
/// @file
/// Identity of the firmware, shown by the health route.
#pragma once

#include "boot/health_section_constants.hpp"

namespace firmware {

/// Name and version of this build, as the health route reports it.
constexpr char kFirmwareName[] = "digiradio-v2-certified";

static_assert(sizeof(kFirmwareName) - 1 <= boot::kMaxHealthFirmwareBytes,
              "the health body limit does not cover this firmware name");

}  // namespace firmware
