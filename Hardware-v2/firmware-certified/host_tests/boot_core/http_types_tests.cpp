// uses-cert: stamp-file GOLD 8146-5AB2-224A-110C
/// @file
/// Host tests of the HTTP value types and of the endpoint interface.

#include <cstdint>
#include <string>
#include <utility>

#include <gtest/gtest.h>

#include "boot/endpoint.hpp"
#include "boot/http_constants.hpp"
#include "boot/http_types.hpp"

namespace {

/// Endpoint that answers every request with its own body and status Ok.
// uses-cert: stamp GOLD 050B-6A79-64EF-F1B5
class EchoEndpoint : public boot::IEndpoint {
public:
    /// Returns the request body unchanged.
    // uses-cert: stamp GOLD 2296-E8CF-F3DD-7653
    boot::HttpResponse handle(const boot::HttpRequest& request) override
    {
        return boot::HttpResponse{boot::HttpStatus::Ok, request.body};
    }
};

/// Request of the given method with the given body.
// uses-cert: stamp GOLD 7583-E4A5-4C37-323D
boot::HttpRequest requestWith(boot::HttpMethod method, std::string body)
{
    return boot::HttpRequest{method, boot::kHealthPath, std::move(body)};
}

}  // namespace

/// An endpoint reached through the interface answers with its own status.
// uses-cert: stamp GOLD 4721-513B-2267-ADB9
TEST(HttpTypes, EndpointThroughInterfaceAnswersTheRequest)
{
    EchoEndpoint echo;
    boot::IEndpoint& endpoint = echo;
    const boot::HttpResponse response =
        endpoint.handle(requestWith(boot::HttpMethod::Post, "payload"));
    EXPECT_EQ(response.status, boot::HttpStatus::Ok);
    EXPECT_EQ(response.body, "payload");
}

/// Each status keeps the code of the HTTP standard it names.
// uses-cert: stamp GOLD 516F-0C09-1D2D-EE7E
TEST(HttpTypes, StatusesKeepTheHttpCodes)
{
    EXPECT_EQ(static_cast<std::uint16_t>(boot::HttpStatus::Ok),
              boot::kHttpStatusOk);
    EXPECT_EQ(static_cast<std::uint16_t>(boot::HttpStatus::BadRequest),
              boot::kHttpStatusBadRequest);
    EXPECT_EQ(static_cast<std::uint16_t>(boot::HttpStatus::NotFound),
              boot::kHttpStatusNotFound);
    EXPECT_EQ(static_cast<std::uint16_t>(boot::HttpStatus::Conflict),
              boot::kHttpStatusConflict);
    EXPECT_EQ(static_cast<std::uint16_t>(boot::HttpStatus::Forbidden),
              boot::kHttpStatusForbidden);
    EXPECT_EQ(static_cast<std::uint16_t>(boot::HttpStatus::TooManyRequests),
              boot::kHttpStatusTooManyRequests);
    EXPECT_EQ(static_cast<std::uint16_t>(boot::HttpStatus::PayloadTooLarge),
              boot::kHttpStatusPayloadTooLarge);
    EXPECT_EQ(static_cast<std::uint16_t>(boot::HttpStatus::InternalError),
              boot::kHttpStatusInternalError);
}
