// uses-cert: stamp-file GOLD 2B68-E7E9-4328-C92C
/// @file
/// Tests of the status lines the server sends for the boot-path codes.
#include <gtest/gtest.h>

#include <cstdint>
#include <string_view>

#include "boot/http_constants.hpp"
#include "boot_shell/http_status_line.hpp"

// uses-cert: stamp GOLD 0C31-06B2-5332-FD47
TEST(HttpStatusLineTest, EachBootCodeHasItsStatusLine)
{
    EXPECT_EQ(boot_shell::statusLineOf(boot::kHttpStatusOk), "200 OK");
    EXPECT_EQ(boot_shell::statusLineOf(boot::kHttpStatusBadRequest),
              "400 Bad Request");
    EXPECT_EQ(boot_shell::statusLineOf(boot::kHttpStatusNotFound),
              "404 Not Found");
    EXPECT_EQ(boot_shell::statusLineOf(boot::kHttpStatusConflict),
              "409 Conflict");
    EXPECT_EQ(boot_shell::statusLineOf(boot::kHttpStatusPayloadTooLarge),
              "413 Payload Too Large");
    EXPECT_EQ(boot_shell::statusLineOf(boot::kHttpStatusInternalError),
              "500 Internal Server Error");
}

// uses-cert: stamp GOLD 345A-E3C8-BE98-929F
TEST(HttpStatusLineTest, UnknownCodeIsAnInternalError)
{
    const std::uint16_t unused = boot::kHttpStatusOk + 1;

    EXPECT_EQ(boot_shell::statusLineOf(unused), "500 Internal Server Error");
}
