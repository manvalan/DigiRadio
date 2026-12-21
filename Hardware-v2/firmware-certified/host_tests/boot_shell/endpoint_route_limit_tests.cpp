// uses-cert: stamp-file GOLD 64D4-CAA1-9DD6-0742
/// @file
/// The body limit of an EndpointRoute.
#include <gtest/gtest.h>

#include <string>

#include "boot/http_constants.hpp"
#include "boot/http_types.hpp"
#include "boot_shell/endpoint_route.hpp"
#include "boot_shell/shell_constants.hpp"
#include "fake_boot_parts.hpp"
#include "fake_esp_http_api.hpp"

namespace {

using boot_shell::kMaxRequestBodyBytes;

/// Delivers a PUT with a body of the given size to a route with the limit,
/// and returns the status answered.
// uses-cert: stamp GOLD 0D31-CF44-303C-4983
std::uint16_t putStatus(boot::IEndpoint& endpoint, std::size_t size)
{
    boot_shell::EndpointRoute route(endpoint, boot::HttpMethod::Put, "/api",
                                    kMaxRequestBodyBytes + 1);
    boot_shell_test::FakeHttpExchange exchange{std::string(size, 'x')};
    route.onRequest(exchange);
    return exchange.state.replyStatus;
}

}  // namespace

// uses-cert: stamp GOLD A165-E5F1-5344-4DF1
TEST(EndpointRouteLimit, AcceptsABodyUpToItsOwnLimit)
{
    boot_shell_test::FakeEndpoint endpoint;

    EXPECT_EQ(putStatus(endpoint, kMaxRequestBodyBytes + 1),
              boot::kHttpStatusOk);
    EXPECT_EQ(endpoint.log->count, 1);
}

// uses-cert: stamp GOLD C3EA-C8AA-5153-73C0
TEST(EndpointRouteLimit, RefusesABodyOverItsOwnLimit)
{
    boot_shell_test::FakeEndpoint endpoint;

    EXPECT_EQ(putStatus(endpoint, kMaxRequestBodyBytes + 2),
              boot::kHttpStatusPayloadTooLarge);
    EXPECT_EQ(endpoint.log->count, 0);
}
