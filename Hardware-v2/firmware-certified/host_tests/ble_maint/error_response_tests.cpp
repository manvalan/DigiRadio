// uses-cert: stamp-file GOLD C486-9CEE-1A5B-5E3E
/// @file
/// Host tests of the error answer shared by the endpoints of the maintenance
/// link.

#include <gtest/gtest.h>

#include "ble_maint/error_response.hpp"

/// The answer has the status and one JSON member with the code.
// uses-cert: stamp GOLD 8C13-8D2C-8784-66CF
TEST(ErrorResponse, HasTheStatusAndTheCode)
{
    const auto response =
        ble_maint::errorResponse(boot::HttpStatus::Forbidden, "some_code");

    EXPECT_EQ(response.status, boot::HttpStatus::Forbidden);
    EXPECT_EQ(response.body, "{\"error\":\"some_code\"}");
}
