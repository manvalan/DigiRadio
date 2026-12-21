// uses-cert: stamp-file GOLD 9C12-8387-5494-980C
/// @file
/// Host tests of the paths the boot path serves over HTTP.

#include <string_view>

#include <gtest/gtest.h>

#include "boot/http_constants.hpp"

namespace {

/// Path of the OTA upload in the safe image. The production image uses the
/// same path, so one upload script serves both images.
constexpr std::string_view kSafeImageOtaPath = "/api/system/ota";

}  // namespace

/// The OTA path matches the one the safe image already answers.
// uses-cert: stamp GOLD FC52-56E5-9138-2A16
TEST(HttpConstants, OtaPathMatchesTheSafeImage)
{
    EXPECT_EQ(std::string_view(boot::kOtaPath), kSafeImageOtaPath);
}
