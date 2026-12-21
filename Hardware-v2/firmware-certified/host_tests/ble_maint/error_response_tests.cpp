// uses-cert: stamp-file GOLD A37E-67C1-3352-88CA
/// @file
/// Host tests of the error answer shared by the endpoints of the maintenance
/// link.

#include <gtest/gtest.h>

#include "ble_maint/error_response.hpp"

/// The answer has the status and one JSON member with the code.
// uses-cert: stamp GOLD 86D3-8457-3228-66F1
TEST(ErrorResponse, HasTheStatusAndTheCode)
{
    const auto response =
        ble_maint::errorResponse(boot::HttpStatus::Forbidden, "some_code");

    EXPECT_EQ(response.status, boot::HttpStatus::Forbidden);
    EXPECT_EQ(response.body, "{\"error\":\"some_code\"}");
}
