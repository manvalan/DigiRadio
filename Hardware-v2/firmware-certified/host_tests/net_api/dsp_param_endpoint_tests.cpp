// uses-cert: stamp-file GOLD 1872-49BB-257C-E540
/// @file
/// GET /api/dsp/params and PUT /api/dsp/param.
#include <gtest/gtest.h>

#include <array>
#include <string>

#include "api/dsp_param_endpoint.hpp"
#include "api_sound_test_constants.hpp"
#include "endpoint_test_support.hpp"
#include "fake_dsp_params.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

constexpr char kWrite[] = R"({"name":"vol","value":0.5})";

/// Bodies that carry no usable name or value.
constexpr auto kBadBodies = std::to_array<const char*>(
    {"{}", R"({"name":"a"})", R"({"value":1})", R"({"name":"","value":1})",
     R"({"name":"a","value":129})", R"({"name":"a","value":-129})",
     R"({"name":"a","value":1e999})", R"({"name":"a","value":"1"})",
     R"({"name":1,"value":1})"});

/// The endpoint over its fakes.
// uses-cert: stamp GOLD 399C-47C8-CB86-E085
struct Rig {
    api_test::FakeDspParams params;
    api_test::FakeCommandGate gate;
    api::DspParamEndpoint endpoint{params, gate};

    // uses-cert: stamp GOLD 8475-C222-2469-34D7
    boot::HttpResponse get()
    {
        return endpoint.handle(requestOf(HttpMethod::Get));
    }

    // uses-cert: stamp GOLD C96C-9708-44E0-43A7
    boot::HttpResponse put(const std::string& body)
    {
        return endpoint.handle(requestOf(HttpMethod::Put, body));
    }
};

/// A write body of a name of that many bytes.
// uses-cert: stamp GOLD 71D6-7925-5422-05E2
std::string writeOfName(std::size_t bytes)
{
    return R"({"name":")" + std::string(bytes, 'a') + R"(","value":1})";
}

}  // namespace

// uses-cert: stamp GOLD 2718-8453-04AE-4D66
TEST(DspParamApi, TheListOfTheS31IsEmpty)
{
    Rig rig;
    const auto response = rig.get();

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, R"({"params":[]})");
    EXPECT_EQ(rig.gate.asked, commands::CommandId::DspRead);
    EXPECT_TRUE(rig.params.writes.empty());
}

// uses-cert: stamp GOLD E49D-B57E-7467-51CD
TEST(DspParamApi, ANamedCellIsListedWithItsAddress)
{
    Rig rig;
    rig.params.named.push_back(
        {*api::DspParamName::make("vol"), api_test::kCellAddress});

    EXPECT_EQ(rig.get().body,
              R"({"params":[{"name":"vol","address":24576}]})");
}

// uses-cert: stamp GOLD EB14-D99F-9EA5-07E3
TEST(DspParamApi, AWriteReachesThePortAndAnswersSaved)
{
    Rig rig;
    const auto response = rig.put(kWrite);

    EXPECT_EQ(response.body, R"({"status":"saved"})");
    ASSERT_EQ(rig.params.writes.size(), 1U);
    EXPECT_EQ(rig.params.writes.front().first.text(), "vol");
    EXPECT_EQ(rig.params.writes.front().second.value(),
              api_test::kHalfGain);
    EXPECT_EQ(rig.gate.asked, commands::CommandId::DspWrite);
}

// uses-cert: stamp GOLD 4F7C-1FFB-7843-79EF
TEST(DspParamApi, AnUnknownNameIsUnknownParam)
{
    Rig rig;
    rig.params.failure = api::PortFailure::NotFound;

    const auto response = rig.put(kWrite);

    EXPECT_EQ(response.status, HttpStatus::NotFound);
    EXPECT_EQ(response.body,
              R"({"status":"error","reason":"unknown_param"})");
}

// uses-cert: stamp GOLD 4470-C925-271E-038F
TEST(DspParamApi, ABodyWithoutNameAndFiniteValueWritesNothing)
{
    Rig rig;
    for (const char* body : kBadBodies) {
        const auto response = rig.put(body);
        EXPECT_EQ(response.status, HttpStatus::BadRequest) << body;
        EXPECT_EQ(response.body,
                  R"({"status":"error","reason":"missing_field"})") << body;
    }
    EXPECT_EQ(rig.put("x").body,
              R"({"status":"error","reason":"invalid_json"})");
    EXPECT_TRUE(rig.params.writes.empty());
}

// uses-cert: stamp GOLD FDD8-85A9-D82A-18A7
TEST(DspParamApi, TheNameIsAtMost32BytesOfPlainText)
{
    Rig rig;
    EXPECT_EQ(rig.put(writeOfName(api::kMaxDspParamNameBytes)).status,
              HttpStatus::Ok);
    EXPECT_EQ(rig.put(writeOfName(api::kMaxDspParamNameBytes + 1)).status,
              HttpStatus::BadRequest);
    EXPECT_EQ(rig.put(R"({"name":"a\nb","value":1})").status,
              HttpStatus::BadRequest);
}

// uses-cert: stamp GOLD 5E4C-E764-8CA8-638D
TEST(DspParamApi, APortFailureKeepsItsRow)
{
    Rig rig;
    rig.params.failure = api::PortFailure::AnalogOff;
    api_test::expectFailure(rig.put(kWrite), api::PortDomain::Audio,
                            api::PortFailure::AnalogOff);
    api_test::expectFailure(rig.get(), api::PortDomain::Audio,
                            api::PortFailure::AnalogOff);
    rig.params.failure = api::PortFailure::Rejected;
    EXPECT_EQ(rig.put(kWrite).body,
              R"({"status":"error","reason":"dsp_failed"})");
}

// uses-cert: stamp GOLD ABA9-C2BF-F953-AA2F
TEST(DspParamApi, ARefusedCommandAndAPostReachNoPort)
{
    Rig rig;
    api_test::expectNotServed(rig.endpoint, HttpMethod::Post);
    rig.gate.answer = commands::Verdict::Denied;
    api_test::expectForbidden(rig.get());
    api_test::expectForbidden(rig.put(kWrite));
    EXPECT_TRUE(rig.params.writes.empty());
}
