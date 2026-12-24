// uses-cert: stamp-file GOLD 15D8-C9E0-2465-B1A9
/// @file
/// What the endpoint tests share: a gate, requests and the failures.
#pragma once

#include <array>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "api/command_gate.hpp"
#include "api/endpoint_answers.hpp"
#include "api/long_endpoint.hpp"
#include "boot/endpoint.hpp"

namespace api_test {

/// A gate that answers what the test chose and keeps the command asked.
// uses-cert: stamp GOLD CCEB-ABBC-733A-2B0B
class FakeCommandGate final : public api::ICommandGate {
public:
    /// Answer given to every command.
    commands::Verdict answer = commands::Verdict::Allowed;
    /// Last command asked about.
    mutable std::optional<commands::CommandId> asked;

    /// The chosen answer.
    // uses-cert: stamp GOLD CCF3-B45B-01C8-6E01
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
     api::PortFailure::NotAvailable, api::PortFailure::TuneFailed});

/// A long endpoint seen as a plain one: the refusal, else the completion,
/// both on the calling thread.
// uses-cert: stamp GOLD 646F-72CC-F293-17CF
class LongAsEndpoint final : public boot::IEndpoint {
public:
    /// Wraps the long endpoint, which must outlive this one.
    // uses-cert: stamp GOLD 8504-7D16-1987-3E44
    explicit LongAsEndpoint(api::ILongEndpoint &inner) : inner_(inner) {}

    /// What the long route and its worker would answer.
    // uses-cert: stamp GOLD 3187-02E1-7016-EF4D
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest &request) override
    {
        const auto refused = inner_.refusal(request);
        return refused ? *refused : inner_.complete(request);
    }

private:
    api::ILongEndpoint &inner_;
};

/// A request with a method and a body.
// uses-cert: stamp GOLD 63E7-2850-462B-B020
inline boot::HttpRequest requestOf(boot::HttpMethod method,
                                   const std::string &body = std::string())
{
    return boot::HttpRequest{method, "/api", body};
}

/// The answer of a method the endpoint does not serve.
// uses-cert: stamp GOLD 43CD-6FBD-13EF-E77B
inline void expectNotServed(boot::IEndpoint &endpoint,
                            boot::HttpMethod method)
{
    const auto response = endpoint.handle(requestOf(method));

    EXPECT_EQ(response.status, boot::HttpStatus::NotFound);
    EXPECT_TRUE(response.body.empty());
}

/// The answer of a port failure of one family.
// uses-cert: stamp GOLD 8214-5324-1945-8BD6
inline void expectFailure(const boot::HttpResponse &response,
                          api::PortDomain domain, api::PortFailure failure)
{
    const auto expected = api::portFailureResponse(domain, failure);

    EXPECT_EQ(response.status, expected.status);
    EXPECT_EQ(response.body, expected.body);
}

/// The answer to a command the registry refuses.
// uses-cert: stamp GOLD BB00-634B-A877-4453
inline void expectForbidden(const boot::HttpResponse &response)
{
    EXPECT_EQ(response.status, boot::HttpStatus::Forbidden);
    EXPECT_EQ(response.body, R"({"status":"error","reason":"forbidden"})");
}

}  // namespace api_test
