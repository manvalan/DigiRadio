// uses-cert: stamp-file GOLD CC25-47D1-F716-36ED
/// @file
/// Tests of the status lines the server sends for the boot-path codes.
#include <gtest/gtest.h>

#include <cstdint>
#include <string_view>

#include <array>
#include <string>

#include "boot/http_constants.hpp"
#include "boot/http_types.hpp"
#include "boot_shell/http_status_line.hpp"

// uses-cert: stamp GOLD F0AE-0E82-C8F0-C092
TEST(HttpStatusLineTest, EachBootCodeHasItsStatusLine)
{
    EXPECT_EQ(boot_shell::statusLineOf(boot::kHttpStatusOk), "200 OK");
    EXPECT_EQ(boot_shell::statusLineOf(boot::kHttpStatusAccepted),
              "202 Accepted");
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

// uses-cert: stamp GOLD FCF2-43A2-2F6F-2413
TEST(HttpStatusLineTest, UnknownCodeIsAnInternalError)
{
    const std::uint16_t unused = boot::kHttpStatusOk + 1;

    EXPECT_EQ(boot_shell::statusLineOf(unused), "500 Internal Server Error");
}

/// Every status a boot endpoint can answer has a line of its own, starting
/// with its code; none falls back to the unknown line by mistake.
// uses-cert: stamp GOLD 8C88-1AE1-2817-7405
TEST(HttpStatusLineTest, EveryHttpStatusHasItsOwnLine)
{
    using boot::HttpStatus;
    const std::array all{
        HttpStatus::Ok,       HttpStatus::BadRequest,
        HttpStatus::Accepted,
        HttpStatus::Forbidden, HttpStatus::NotFound,
        HttpStatus::Conflict, HttpStatus::PayloadTooLarge,
        HttpStatus::TooManyRequests, HttpStatus::InternalError,
        HttpStatus::UnprocessableContent, HttpStatus::BadGateway};

    for (const HttpStatus status : all) {
        const auto code = static_cast<std::uint16_t>(status);
        const std::string_view line = boot_shell::statusLineOf(code);
        EXPECT_TRUE(line.starts_with(std::to_string(code))) << line;
    }
}

// uses-cert: stamp GOLD CCDC-511A-5B70-C64B
TEST(HttpStatusLineTest, AcceptedHasItsOwnLine)
{
    const auto code = static_cast<std::uint16_t>(boot::HttpStatus::Accepted);

    EXPECT_EQ(boot_shell::statusLineOf(code), "202 Accepted");
}
