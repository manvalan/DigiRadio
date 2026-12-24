// uses-cert: stamp-file GOLD 5D35-5769-DF4F-3FEE
/// @file
/// The stand-ins of the routes whose part a later stage composes.
#include <gtest/gtest.h>

#include <array>
#include <string_view>

#include "api/json_keys.hpp"
#include "api/status_answers.hpp"
#include "composition/not_composed_endpoint.hpp"

namespace {

/// A POST with an empty body.
const boot::HttpRequest kPost{boot::HttpMethod::Post, "/api", ""};

}  // namespace

// uses-cert: stamp GOLD 10B8-FF1D-46D2-345F
TEST(NotComposedEndpoint, AnswersInTheErrorShapeOfTheContract)
{
    composition::NotComposedEndpoint plain;
    composition::NotComposedLongEndpoint longRoute;
    constexpr std::string_view kBody =
        R"({"status":"error","reason":"not_composed"})";

    EXPECT_EQ(plain.handle(kPost).body, kBody);
    EXPECT_EQ(longRoute.refusal(kPost).value_or(boot::HttpResponse{}).body,
              kBody);
}

// uses-cert: stamp GOLD 3850-6D01-B499-22A9
TEST(NotComposedLongEndpoint, RefusesEveryRequestWithNotComposed)
{
    composition::NotComposedLongEndpoint endpoint;

    const auto refused = endpoint.refusal(kPost);

    ASSERT_TRUE(refused.has_value());
    EXPECT_EQ(refused->status, boot::HttpStatus::ServiceUnavailable);
    EXPECT_EQ(refused->body,
              api::errorAnswer(api::tokens::kNotComposed));
    EXPECT_EQ(endpoint.complete(kPost).status,
              boot::HttpStatus::ServiceUnavailable);
}

// uses-cert: stamp GOLD 026B-5502-F901-1E4D
TEST(NoSlideStore, NeverHasASlide)
{
    const composition::NoSlideStore store;
    std::array<std::byte, 1> out{};

    EXPECT_EQ(store.current().error(), api::PortFailure::NotFound);
    EXPECT_EQ(store.read(api::SlideId{0}, core::Size<core::bytes>{0}, out)
                  .error(),
              api::PortFailure::NotFound);
}
