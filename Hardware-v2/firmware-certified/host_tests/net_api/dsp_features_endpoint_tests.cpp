// uses-cert: stamp-file GOLD FF49-47F9-E2A6-3231
/// @file
/// GET and PUT /api/dsp/features.
#include <gtest/gtest.h>

#include <string>

#include "api/dsp_features_endpoint.hpp"
#include "dsp_features_test_constants.hpp"
#include "endpoint_test_support.hpp"
#include "fake_dsp_features.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

constexpr char kInvalid[] = R"({"error":"invalid_features"})";

/// The endpoint over its fakes.
// uses-cert: stamp GOLD A152-07A6-65FA-D30E
struct Rig {
    api_test::FakeDspFeatures features;
    api_test::FakeCommandGate gate;
    api::DspFeaturesEndpoint endpoint{features, gate};

    // uses-cert: stamp GOLD EB3F-10AD-512D-D75F
    boot::HttpResponse get()
    {
        return endpoint.handle(requestOf(HttpMethod::Get));
    }

    // uses-cert: stamp GOLD CA35-895F-C67B-9894
    boot::HttpResponse put(const std::string& body)
    {
        return endpoint.handle(requestOf(HttpMethod::Put, body));
    }

    // uses-cert: stamp GOLD C197-A0D3-EF07-3595
    HttpStatus putOne(const char* key, const char* value)
    {
        return put(std::string("{\"") + key + "\":" + value + "}").status;
    }
};

/// The limits are taken and the values past them are not.
// uses-cert: stamp GOLD 5117-9A91-5168-71FA
void expectLimits(const api_test::KeyLimits& limits)
{
    Rig rig;

    EXPECT_EQ(rig.putOne(limits.key, limits.min), HttpStatus::Ok)
        << limits.key;
    EXPECT_EQ(rig.putOne(limits.key, limits.max), HttpStatus::Ok)
        << limits.key;
    EXPECT_EQ(rig.putOne(limits.key, limits.below), HttpStatus::BadRequest)
        << limits.key;
    EXPECT_EQ(rig.putOne(limits.key, limits.above), HttpStatus::BadRequest)
        << limits.key;
    EXPECT_EQ(rig.features.changes.size(), 2U) << limits.key;
}

}  // namespace

// uses-cert: stamp GOLD D8BA-4915-5662-5ABB
TEST(DspFeaturesApi, TheStateIsSerializedAsTheLegacyDid)
{
    Rig rig;
    const auto response = rig.get();

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, api_test::kDefaultJson);
    EXPECT_EQ(rig.gate.asked, commands::CommandId::DspRead);
    EXPECT_TRUE(rig.features.changes.empty());
}

// uses-cert: stamp GOLD 8197-C3E4-A45F-F29D
TEST(DspFeaturesApi, TheNamedValuesAreWritten)
{
    Rig rig;
    rig.features.view.adaptive.content = api::HeardContent::Speech;
    rig.features.view.foreign = api::ProgramOrigin::Foreign;
    rig.features.view.settings.test = api::TestSignal::Pink;

    const std::string body = rig.get().body;

    EXPECT_NE(body.find(R"("adaptive_content":"speech")"),
              std::string::npos);
    EXPECT_NE(body.find(R"("foreign_program":true,"test":"pink"})"),
              std::string::npos);
}

// uses-cert: stamp GOLD F879-0A24-9861-2E60
TEST(DspFeaturesApi, AChangeCarriesOnlyTheGivenKeys)
{
    Rig rig;
    const auto response = rig.put(
        R"({"mono":true,"eq7_hz":100,"test":"tone","nothing":3})");

    EXPECT_EQ(response.body, api_test::kDefaultJson);
    EXPECT_EQ(rig.gate.asked, commands::CommandId::DspWrite);
    ASSERT_EQ(rig.features.changes.size(), 1U);
    const api::DspFeatureChange& change = rig.features.changes.front();
    EXPECT_EQ(change.stage.mono, api::SwitchState::On);
    EXPECT_EQ(change.test, api::TestSignal::Tone);
    EXPECT_TRUE(change.eq[1].frequency.has_value());
    EXPECT_FALSE(change.eq[0].frequency.has_value());
    EXPECT_FALSE(change.stage.balance.has_value());
    EXPECT_FALSE(change.tone.loudness.has_value());
}

// uses-cert: stamp GOLD 9E22-A8E0-09E1-F9B7
TEST(DspFeaturesApi, EveryKeyStopsAtItsLimits)
{
    for (const api_test::KeyLimits& limits : api_test::kLimits) {
        expectLimits(limits);
    }
}

// uses-cert: stamp GOLD 60E2-5452-36AC-856A
TEST(DspFeaturesApi, OneWrongMemberAppliesNothing)
{
    Rig rig;
    for (const char* body : api_test::kWrongBodies) {
        const auto response = rig.put(body);
        EXPECT_EQ(response.status, HttpStatus::BadRequest) << body;
        EXPECT_EQ(response.body, kInvalid) << body;
    }
    EXPECT_TRUE(rig.features.changes.empty());
}

// uses-cert: stamp GOLD 757B-4643-9506-2F37
TEST(DspFeaturesApi, AnEmptyBodyIsNamedSo)
{
    Rig rig;
    const auto response = rig.put("");

    EXPECT_EQ(response.status, HttpStatus::BadRequest);
    EXPECT_EQ(response.body, R"({"error":"empty_body"})");
    EXPECT_TRUE(rig.features.changes.empty());
}

// uses-cert: stamp GOLD C8DD-F629-6C7E-E64C
TEST(DspFeaturesApi, APortFailureKeepsItsRow)
{
    Rig rig;
    rig.features.failure = api::PortFailure::AnalogOff;

    api_test::expectFailure(rig.get(), api::PortDomain::Audio,
                            api::PortFailure::AnalogOff);
    api_test::expectFailure(rig.put("{}"), api::PortDomain::Audio,
                            api::PortFailure::AnalogOff);
    rig.features.failure = api::PortFailure::Rejected;
    EXPECT_EQ(rig.put("{}").body,
              R"({"status":"error","reason":"dsp_failed"})");
}

// uses-cert: stamp GOLD 3564-9FF8-8583-5514
TEST(DspFeaturesApi, ARefusedCommandAndAPostReachNoPort)
{
    Rig rig;
    api_test::expectNotServed(rig.endpoint, HttpMethod::Post);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.get());
    api_test::expectForbidden(rig.put("{}"));
    EXPECT_TRUE(rig.features.changes.empty());
}
