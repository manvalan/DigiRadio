// uses-cert: stamp-file GOLD 3852-26CC-8EEE-53D9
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
// uses-cert: stamp GOLD 8A83-756C-6AB0-10FB
TEST(HttpConstants, OtaPathMatchesTheSafeImage)
{
    EXPECT_EQ(std::string_view(boot::kOtaPath), kSafeImageOtaPath);
}
