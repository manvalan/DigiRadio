// uses-cert: stamp-file GOLD D98F-B8F2-DB6D-3AD4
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
// uses-cert: stamp GOLD 38B6-D0C4-70D6-7551
struct Rig {
    api_test::FakeDspParams params;
    api_test::FakeCommandGate gate;
    api::DspParamEndpoint endpoint{params, gate};

    // uses-cert: stamp GOLD 90BF-66D4-0993-B6E5
    boot::HttpResponse get()
    {
        return endpoint.handle(requestOf(HttpMethod::Get));
    }

    // uses-cert: stamp GOLD 3C3B-94D9-65C8-A398
    boot::HttpResponse put(const std::string& body)
    {
        return endpoint.handle(requestOf(HttpMethod::Put, body));
    }
};

/// A write body of a name of that many bytes.
// uses-cert: stamp GOLD A31A-08C6-FDCB-DFBC
std::string writeOfName(std::size_t bytes)
{
    return R"({"name":")" + std::string(bytes, 'a') + R"(","value":1})";
}

}  // namespace

// uses-cert: stamp GOLD 2E17-A49D-EEC9-D7D8
TEST(DspParamApi, TheListOfTheS31IsEmpty)
{
    Rig rig;
    const auto response = rig.get();

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, R"({"params":[]})");
    EXPECT_EQ(rig.gate.asked, commands::CommandId::DspRead);
    EXPECT_TRUE(rig.params.writes.empty());
}

// uses-cert: stamp GOLD F3D7-0C00-E95D-DF51
TEST(DspParamApi, ANamedCellIsListedWithItsAddress)
{
    Rig rig;
    rig.params.named.push_back(
        {*api::DspParamName::make("vol"), api_test::kCellAddress});

    EXPECT_EQ(rig.get().body,
              R"({"params":[{"name":"vol","address":24576}]})");
}

// uses-cert: stamp GOLD C01A-9357-8ACE-1407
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

// uses-cert: stamp GOLD 516C-F6DC-9118-7D3A
TEST(DspParamApi, AnUnknownNameIsUnknownParam)
{
    Rig rig;
    rig.params.failure = api::PortFailure::NotFound;

    const auto response = rig.put(kWrite);

    EXPECT_EQ(response.status, HttpStatus::NotFound);
    EXPECT_EQ(response.body,
              R"({"status":"error","reason":"unknown_param"})");
}

// uses-cert: stamp GOLD 658B-A7B5-809D-DCF7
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

// uses-cert: stamp GOLD A263-B55E-3C78-4982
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

// uses-cert: stamp GOLD 2D72-B079-4CA2-D0A8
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

// uses-cert: stamp GOLD 69DC-5DAE-9961-414B
TEST(DspParamApi, ARefusedCommandAndAPostReachNoPort)
{
    Rig rig;
    api_test::expectNotServed(rig.endpoint, HttpMethod::Post);
    rig.gate.answer = commands::Verdict::Denied;
    api_test::expectForbidden(rig.get());
    api_test::expectForbidden(rig.put(kWrite));
    EXPECT_TRUE(rig.params.writes.empty());
}
