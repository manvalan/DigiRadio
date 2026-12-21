// uses-cert: stamp-file GOLD E2D8-BAAC-DCB5-D1EB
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
// uses-cert: stamp GOLD F1B6-987F-73F0-F197
class EchoEndpoint : public boot::IEndpoint {
public:
    /// Returns the request body unchanged.
    // uses-cert: stamp GOLD BF86-E592-52E8-1E94
    boot::HttpResponse handle(const boot::HttpRequest& request) override
    {
        return boot::HttpResponse{boot::HttpStatus::Ok, request.body};
    }
};

/// Request of the given method with the given body.
// uses-cert: stamp GOLD 344F-500B-3879-6396
boot::HttpRequest requestWith(boot::HttpMethod method, std::string body)
{
    return boot::HttpRequest{method, boot::kHealthPath, std::move(body)};
}

}  // namespace

/// An endpoint reached through the interface answers with its own status.
// uses-cert: stamp GOLD 88B5-5160-2028-C9AD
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
// uses-cert: stamp GOLD 1895-4F2F-8233-71C9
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
