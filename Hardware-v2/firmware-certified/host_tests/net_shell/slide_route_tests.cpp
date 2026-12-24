// uses-cert: stamp-file GOLD EF2B-A7F8-7FFA-DC0F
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
// uses-cert: stamp GOLD 3376-515F-7A5C-4EDF
std::string longSlide()
{
    std::string bytes(kBlock + kBlock + kSlideTail, 'a');
    std::fill_n(bytes.begin() + kBlock, kBlock, 'b');
    std::fill(bytes.begin() + kBlock + kBlock, bytes.end(), 'c');
    return bytes;
}

/// The store, the gate and the route over them.
// uses-cert: stamp GOLD F595-9C1F-60EF-6365
struct Rig {
    net_shell_test::FakeSlideStore store;
    api_test::FakeCommandGate gate;
    net_shell::SlideRoute route{store, gate};
    FakeHttpExchange exchange{std::string()};

    // uses-cert: stamp GOLD FA22-77D6-14BF-387E
    Rig() { store.script.bytes = longSlide(); }

    // uses-cert: stamp GOLD 1F93-4C32-6EBB-DEB0
    const std::vector<std::string>& calls()
    {
        route.onRequest(exchange);
        return exchange.stream.calls;
    }
};

/// The blocks of a text, each as the fake records it.
// uses-cert: stamp GOLD 0223-ED97-A6A5-F928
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
// uses-cert: stamp GOLD BABC-594D-E56F-93B9
std::vector<std::string> answered(std::uint16_t status,
                                  const std::string& body)
{
    return {"status:" + std::to_string(status), "body:" + body};
}

}  // namespace

// uses-cert: stamp GOLD 0456-3290-4F57-CEAE
TEST(SlideRoute, AJpegIsSentByteForByteInBlocks)
{
    Rig rig;

    EXPECT_EQ(rig.calls(),
              blocksOf("image/jpeg", rig.store.script.bytes, kBlock));
    EXPECT_TRUE(rig.route.served());
    EXPECT_EQ(rig.gate.asked, commands::CommandId::RadioRead);
}

// uses-cert: stamp GOLD 1BE2-0B49-11AD-98E3
TEST(SlideRoute, APngSaysItsType)
{
    Rig rig;
    rig.store.script.type = api::ImageType::Png;

    const auto calls = rig.calls();

    ASSERT_FALSE(calls.empty());
    EXPECT_EQ(calls.front(), "type:image/png");
}

// uses-cert: stamp GOLD C841-BF77-06A4-8EC6
TEST(SlideRoute, ShortReadsStillSendEveryByte)
{
    Rig rig;
    rig.store.script.mostPerRead = kSlideTail;

    EXPECT_EQ(rig.calls(),
              blocksOf("image/jpeg", rig.store.script.bytes, kSlideTail));
}

// uses-cert: stamp GOLD 0901-E684-1285-2DF8
TEST(SlideRoute, NoSlideIsNotFound)
{
    Rig rig;
    rig.store.script.missing = api::PortFailure::NotFound;

    EXPECT_EQ(rig.calls(), answered(boot::kHttpStatusNotFound,
                                    R"({"error":"no_slide"})"));
    EXPECT_TRUE(rig.route.served());
}

// uses-cert: stamp GOLD 8B1D-CA7B-6FB7-3A9F
TEST(SlideRoute, ASlideGoneBeforeItsFirstBlockIsNotFound)
{
    Rig rig;
    rig.store.script.goneAt = 0;

    EXPECT_EQ(rig.calls(), answered(boot::kHttpStatusNotFound,
                                    R"({"error":"no_slide"})"));
}

// uses-cert: stamp GOLD 6043-485B-05F5-E87A
TEST(SlideRoute, ASlideThatGoesHalfWayEndsTheAnswerShort)
{
    Rig rig;
    rig.store.script.goneAt = kBlock;

    EXPECT_EQ(rig.calls(),
              blocksOf("image/jpeg",
                       rig.store.script.bytes.substr(0, kBlock), kBlock));
}

// uses-cert: stamp GOLD 67DB-B522-C088-4CAF
TEST(SlideRoute, AFailureOfTheStoreAnswersAsTheTuner)
{
    Rig rig;
    rig.store.script.missing = api::PortFailure::AnalogOff;

    EXPECT_EQ(rig.calls(),
              answered(boot::kHttpStatusServiceUnavailable,
                       R"({"status":"error","reason":"analog_off"})"));
}

// uses-cert: stamp GOLD C765-1E70-B7A8-2511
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

// uses-cert: stamp GOLD 57C8-2FE1-0D3C-EB39
TEST(SlideRoute, ADeniedReadIsForbidden)
{
    Rig rig;
    rig.gate.answer = commands::Verdict::Denied;

    EXPECT_EQ(rig.calls(),
              answered(boot::kHttpStatusForbidden,
                       R"({"status":"error","reason":"forbidden"})"));
}

// uses-cert: stamp GOLD F42D-D350-939D-B087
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
