// uses-cert: stamp-file GOLD 0636-479C-2947-1D1D
/// @file
/// The 503 status of the application API has its own status line.

#include <cstdint>

#include <gtest/gtest.h>

#include "boot/http_types.hpp"
#include "boot_shell/http_status_line.hpp"

namespace {

/// An unavailable device is not reported as an internal error.
// uses-cert: stamp GOLD A90D-C1AC-6FE6-3D15
TEST(HttpUnavailableTest, ServiceUnavailableHasItsStatusLine)
{
    const auto code =
        static_cast<std::uint16_t>(boot::HttpStatus::ServiceUnavailable);

    EXPECT_EQ(code, boot::kHttpStatusServiceUnavailable);
    EXPECT_EQ(boot_shell::statusLineOf(code), "503 Service Unavailable");
}

}  // namespace
