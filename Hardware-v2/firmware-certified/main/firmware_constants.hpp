// uses-cert: stamp-file GOLD 29A5-E4BE-5254-A353
/// @file
/// Identity of the firmware, shown by the health route.
#pragma once

#include <string_view>

#include "boot/health_section_constants.hpp"

namespace firmware {

/// Name and version of this build, as the health route reports it.
constexpr char kFirmwareName[] = "digiradio-v2-certified";

static_assert(sizeof(kFirmwareName) - 1 <= boot::kMaxHealthFirmwareBytes,
              "the health body limit does not cover this firmware name");

/// Manifest address of an emulator test build (main/test_site.cmake); empty
/// in every release, which reads only api::kManifestUrl.
#ifdef DIGIRADIO_TEST_SITE_URL
constexpr std::string_view kTestSiteUrl = DIGIRADIO_TEST_SITE_URL;
#else
constexpr std::string_view kTestSiteUrl{};
#endif

}  // namespace firmware
