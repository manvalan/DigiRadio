// uses-cert: stamp-file GOLD 0846-CAFE-DCD2-F959
/// @file
/// The body limit of an EndpointRoute.
#include <gtest/gtest.h>

#include <string>

#include "boot/byte_size.hpp"
#include "boot/http_constants.hpp"
#include "boot/http_types.hpp"
#include "boot_shell/endpoint_route.hpp"
#include "boot_shell/shell_constants.hpp"
#include "fake_boot_parts.hpp"
#include "fake_esp_http_api.hpp"

namespace {

/// The default limit as the count of bytes a std::string takes.
constexpr auto kDefaultLimit = static_cast<std::size_t>(
    boot_shell::kMaxRequestBodyBytes.value());

/// Delivers a PUT with a body of the given size to a route with the limit,
/// and returns the status answered.
// uses-cert: stamp GOLD 9371-6E22-2432-D572
std::uint16_t putStatus(boot::IEndpoint& endpoint, std::size_t size)
{
    boot_shell::EndpointRoute route(endpoint, boot::HttpMethod::Put, "/api",
                                    boot::byteSize(kDefaultLimit + 1));
    boot_shell_test::FakeHttpExchange exchange{std::string(size, 'x')};
    route.onRequest(exchange);
    return exchange.state.replyStatus;
}

}  // namespace

// uses-cert: stamp GOLD 3C3F-DC02-F0E7-807E
TEST(EndpointRouteLimit, AcceptsABodyUpToItsOwnLimit)
{
    boot_shell_test::FakeEndpoint endpoint;

    EXPECT_EQ(putStatus(endpoint, kDefaultLimit + 1),
              boot::kHttpStatusOk);
    EXPECT_EQ(endpoint.log->count, 1);
}

// uses-cert: stamp GOLD C28A-09FA-B8D0-502E
TEST(EndpointRouteLimit, RefusesABodyOverItsOwnLimit)
{
    boot_shell_test::FakeEndpoint endpoint;

    EXPECT_EQ(putStatus(endpoint, kDefaultLimit + 2),
              boot::kHttpStatusPayloadTooLarge);
    EXPECT_EQ(endpoint.log->count, 0);
}

// uses-cert: stamp GOLD FD16-1B8E-3E06-253E
TEST(EndpointRouteLimit, ARequestWithoutABodyStillReachesTheEndpoint)
{
    boot_shell_test::FakeEndpoint endpoint;

    EXPECT_EQ(putStatus(endpoint, 0), boot::kHttpStatusOk);
    EXPECT_EQ(endpoint.log->count, 1);
}
