// uses-cert: stamp-file GOLD A8AA-46F8-430E-8D9E
/// @file
/// The 503 status of the application API has its own status line.

#include <cstdint>

#include <gtest/gtest.h>

#include "boot/http_types.hpp"
#include "boot_shell/http_status_line.hpp"

namespace {

/// An unavailable device is not reported as an internal error.
// uses-cert: stamp GOLD A283-64BE-69D3-3C4B
TEST(HttpUnavailableTest, ServiceUnavailableHasItsStatusLine)
{
    const auto code =
        static_cast<std::uint16_t>(boot::HttpStatus::ServiceUnavailable);

    EXPECT_EQ(code, boot::kHttpStatusServiceUnavailable);
    EXPECT_EQ(boot_shell::statusLineOf(code), "503 Service Unavailable");
}

}  // namespace
