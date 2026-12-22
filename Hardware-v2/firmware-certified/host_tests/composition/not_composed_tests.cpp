// uses-cert: stamp-file GOLD 3210-2402-9A5B-B264
/// @file
/// The stand-ins of the routes whose part a later stage composes.
#include <gtest/gtest.h>

#include <array>

#include "composition/composition_constants.hpp"
#include "composition/not_composed_endpoint.hpp"

namespace {

/// A POST with an empty body.
const boot::HttpRequest kPost{boot::HttpMethod::Post, "/api", ""};

}  // namespace

// uses-cert: stamp GOLD 9FDD-784B-ADE2-A925
TEST(NotComposedLongEndpoint, RefusesEveryRequestWithNotComposed)
{
    composition::NotComposedLongEndpoint endpoint;

    const auto refused = endpoint.refusal(kPost);

    ASSERT_TRUE(refused.has_value());
    EXPECT_EQ(refused->status, boot::HttpStatus::ServiceUnavailable);
    EXPECT_EQ(refused->body, composition::kNotComposedBody);
    EXPECT_EQ(endpoint.complete(kPost).status,
              boot::HttpStatus::ServiceUnavailable);
}

// uses-cert: stamp GOLD ABC8-2F9B-69B8-35AD
TEST(NoSlideStore, NeverHasASlide)
{
    const composition::NoSlideStore store;
    std::array<std::byte, 1> out{};

    EXPECT_EQ(store.current().error(), api::PortFailure::NotFound);
    EXPECT_EQ(store.read(api::SlideId{0}, core::Size<core::bytes>{0}, out)
                  .error(),
              api::PortFailure::NotFound);
}
