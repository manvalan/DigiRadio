// uses-cert: stamp-file GOLD EC89-AE01-130F-5973
/// @file
/// GET /api/tuner/slide: the bytes of the store, in blocks.

#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <vector>

#include "api/route_table.hpp"
#include "endpoint_test_support.hpp"
#include "fake_esp_http_api.hpp"
#include "fake_slide_store.hpp"
#include "net_shell/slide_route.hpp"
#include "slide_test_constants.hpp"

namespace {

using boot_shell_test::FakeHttpExchange;
using net_shell_test::kBlock;
using net_shell_test::kSlideTail;

/// A slide longer than two blocks, whose bytes tell their places apart.
// uses-cert: stamp GOLD D12A-A3A3-AEA7-DA5B
std::string longSlide()
{
    std::string bytes(kBlock + kBlock + kSlideTail, 'a');
    std::fill_n(bytes.begin() + kBlock, kBlock, 'b');
    std::fill(bytes.begin() + kBlock + kBlock, bytes.end(), 'c');
    return bytes;
}

/// The store, the gate and the route over them.
// uses-cert: stamp GOLD 0BAF-9A38-4866-217B
struct Rig {
    net_shell_test::FakeSlideStore store;
    api_test::FakeCommandGate gate;
    net_shell::SlideRoute route{store, gate};
    FakeHttpExchange exchange{std::string()};

    // uses-cert: stamp GOLD D2BD-4318-BEB3-3173
    Rig() { store.script.bytes = longSlide(); }

    // uses-cert: stamp GOLD 4E74-2472-EBEA-F3C7
    const std::vector<std::string>& calls()
    {
        route.onRequest(exchange);
        return exchange.stream.calls;
    }
};

/// The blocks of a text, each as the fake records it.
// uses-cert: stamp GOLD 8F24-ED29-05D8-3B7C
std::vector<std::string> blocksOf(const std::string& type,
                                  const std::string& bytes, std::size_t each)
{
    std::vector<std::string> calls{"type:" + type};
    for (std::size_t from = 0; from < bytes.size(); from += each) {
        calls.push_back("chunk:" + bytes.substr(from, each));
    }
    calls.emplace_back("end");
    return calls;
}

/// An answer that is not streamed, as the fake records it.
// uses-cert: stamp GOLD 8D8C-AC20-B2E7-6FA4
std::vector<std::string> answered(std::uint16_t status,
                                  const std::string& body)
{
    return {"status:" + std::to_string(status), "body:" + body};
}

}  // namespace

// uses-cert: stamp GOLD D2FB-0093-5CA9-AA78
TEST(SlideRoute, AJpegIsSentByteForByteInBlocks)
{
    Rig rig;

    EXPECT_EQ(rig.calls(),
              blocksOf("image/jpeg", rig.store.script.bytes, kBlock));
    EXPECT_TRUE(rig.route.served());
    EXPECT_EQ(rig.gate.asked, commands::CommandId::RadioRead);
}

// uses-cert: stamp GOLD 4832-5DBB-6AD8-BEB1
TEST(SlideRoute, APngSaysItsType)
{
    Rig rig;
    rig.store.script.type = api::ImageType::Png;

    const auto calls = rig.calls();

    ASSERT_FALSE(calls.empty());
    EXPECT_EQ(calls.front(), "type:image/png");
}

// uses-cert: stamp GOLD C415-2F0E-1925-EC65
TEST(SlideRoute, ShortReadsStillSendEveryByte)
{
    Rig rig;
    rig.store.script.mostPerRead = kSlideTail;

    EXPECT_EQ(rig.calls(),
              blocksOf("image/jpeg", rig.store.script.bytes, kSlideTail));
}

// uses-cert: stamp GOLD 6E9D-7018-EAA6-0911
TEST(SlideRoute, NoSlideIsNotFound)
{
    Rig rig;
    rig.store.script.missing = api::PortFailure::NotFound;

    EXPECT_EQ(rig.calls(), answered(boot::kHttpStatusNotFound,
                                    R"({"error":"no_slide"})"));
    EXPECT_TRUE(rig.route.served());
}

// uses-cert: stamp GOLD 04A9-CEB1-4033-4524
TEST(SlideRoute, ASlideGoneBeforeItsFirstBlockIsNotFound)
{
    Rig rig;
    rig.store.script.goneAt = 0;

    EXPECT_EQ(rig.calls(), answered(boot::kHttpStatusNotFound,
                                    R"({"error":"no_slide"})"));
}

// uses-cert: stamp GOLD 456E-DD09-3AA9-23C9
TEST(SlideRoute, ASlideThatGoesHalfWayEndsTheAnswerShort)
{
    Rig rig;
    rig.store.script.goneAt = kBlock;

    EXPECT_EQ(rig.calls(),
              blocksOf("image/jpeg",
                       rig.store.script.bytes.substr(0, kBlock), kBlock));
}

// uses-cert: stamp GOLD E2E8-D435-90F7-CC52
TEST(SlideRoute, AFailureOfTheStoreAnswersAsTheTuner)
{
    Rig rig;
    rig.store.script.missing = api::PortFailure::AnalogOff;

    EXPECT_EQ(rig.calls(),
              answered(boot::kHttpStatusServiceUnavailable,
                       R"({"status":"error","reason":"analog_off"})"));
}

// uses-cert: stamp GOLD 81D4-7EDA-EFD4-090F
TEST(SlideRoute, ABodyOverTheLimitOfTheRowIsRefused)
{
    net_shell_test::FakeSlideStore store;
    api_test::FakeCommandGate gate;
    net_shell::SlideRoute route{store, gate};
    FakeHttpExchange exchange{std::string(
        api::kSlideRoutes.front().maxBody.value() + 1, ' ')};

    route.onRequest(exchange);

    EXPECT_EQ(exchange.state.replyStatus,
              boot::kHttpStatusPayloadTooLarge);
    EXPECT_EQ(exchange.state.replyBody, R"({"error":"body_too_large"})");
}

// uses-cert: stamp GOLD 9A4F-4726-3FF9-63DF
TEST(SlideRoute, ADeniedReadIsForbidden)
{
    Rig rig;
    rig.gate.answer = commands::Verdict::Denied;

    EXPECT_EQ(rig.calls(),
              answered(boot::kHttpStatusForbidden,
                       R"({"status":"error","reason":"forbidden"})"));
}

// uses-cert: stamp GOLD 4C92-5E08-8B52-882D
TEST(SlideRoute, ABlockThatCannotBeSentEndsNothing)
{
    Rig rig;
    rig.exchange.stream.failingChunk = 1;

    const auto calls = rig.calls();

    ASSERT_FALSE(calls.empty());
    EXPECT_EQ(calls.back(),
              "chunk:" + rig.store.script.bytes.substr(0, kBlock));
    EXPECT_FALSE(rig.route.served());
}
