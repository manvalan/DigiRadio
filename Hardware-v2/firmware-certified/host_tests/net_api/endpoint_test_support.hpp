// uses-cert: stamp-file GOLD E9E0-60AF-C1C1-7088
/// @file
/// What the endpoint tests share: a gate, requests and the failures.
#pragma once

#include <array>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "api/command_gate.hpp"
#include "api/endpoint_answers.hpp"
#include "boot/endpoint.hpp"

namespace api_test {

/// A gate that answers what the test chose and keeps the command asked.
// uses-cert: stamp GOLD F287-DBDA-F712-B3C0
class FakeCommandGate final : public api::ICommandGate {
public:
    /// Answer given to every command.
    commands::Verdict answer = commands::Verdict::Allowed;
    /// Last command asked about.
    mutable std::optional<commands::CommandId> asked;

    /// The chosen answer.
    // uses-cert: stamp GOLD 4D56-69F5-71D6-E8D9
    [[nodiscard]] commands::Verdict verdict(
        commands::CommandId id) const override
    {
        asked.emplace(id);
        return answer;
    }
};

/// Every failure a port can answer.
constexpr auto kAllFailures = std::to_array<api::PortFailure>(
    {api::PortFailure::Unavailable, api::PortFailure::AnalogOff,
     api::PortFailure::NotBooted, api::PortFailure::Timeout,
     api::PortFailure::Rejected, api::PortFailure::NotFound,
     api::PortFailure::StoreFailed, api::PortFailure::Busy,
     api::PortFailure::NotAvailable});

/// A request with a method and a body.
// uses-cert: stamp GOLD 7F08-9200-1307-8844
inline boot::HttpRequest requestOf(boot::HttpMethod method,
                                   const std::string &body = std::string())
{
    return boot::HttpRequest{method, "/api", body};
}

/// The answer of a method the endpoint does not serve.
// uses-cert: stamp GOLD 6974-9896-7710-6B16
inline void expectNotServed(boot::IEndpoint &endpoint,
                            boot::HttpMethod method)
{
    const auto response = endpoint.handle(requestOf(method));

    EXPECT_EQ(response.status, boot::HttpStatus::NotFound);
    EXPECT_TRUE(response.body.empty());
}

/// The answer of a port failure of one family.
// uses-cert: stamp GOLD 81A2-C478-7C94-E890
inline void expectFailure(const boot::HttpResponse &response,
                          api::PortDomain domain, api::PortFailure failure)
{
    const auto expected = api::portFailureResponse(domain, failure);

    EXPECT_EQ(response.status, expected.status);
    EXPECT_EQ(response.body, expected.body);
}

/// The answer to a command the registry refuses.
// uses-cert: stamp GOLD B7BF-8346-6334-5E60
inline void expectForbidden(const boot::HttpResponse &response)
{
    EXPECT_EQ(response.status, boot::HttpStatus::Forbidden);
    EXPECT_EQ(response.body, R"({"status":"error","reason":"forbidden"})");
}

}  // namespace api_test
