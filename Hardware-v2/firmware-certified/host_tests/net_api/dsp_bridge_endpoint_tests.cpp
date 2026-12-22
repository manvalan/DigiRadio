// uses-cert: stamp-file GOLD 3472-0D58-67A1-2AC5
/// @file
/// POST /api/dsp/bridge/on and off.
#include <gtest/gtest.h>

#include <array>
#include <string>

#include "api/dsp_bridge_endpoint.hpp"
#include "endpoint_test_support.hpp"
#include "fake_sigma_bridge.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

constexpr char kPeer[] = R"({"peer":"192.168.1.20"})";

/// Bodies that name no peer.
constexpr auto kBadPeers = std::to_array<const char*>(
    {"{}", R"({"peer":""})", R"({"peer":"host.local"})",
     R"({"peer":"0.0.0.1"})", R"({"peer":"224.0.0.1"})", R"({"peer":1})"});

/// A refusal of the bridge and what the app reads.
// uses-cert: stamp GOLD 09C6-8366-0B18-B4FC
struct Refused {
    dsp::BridgeError error;
    HttpStatus status;
    const char* reason;
};

constexpr auto kRefusals = std::to_array<Refused>(
    {{dsp::BridgeError::AnalogOff, HttpStatus::ServiceUnavailable,
      "analog_off"},
     {dsp::BridgeError::UpdateRunning, HttpStatus::Conflict,
      "ota_in_progress"},
     {dsp::BridgeError::NoMemory, HttpStatus::ServiceUnavailable,
      "no_memory"},
     {dsp::BridgeError::U14Busy, HttpStatus::Conflict, "busy"},
     {dsp::BridgeError::AlreadyOpen, HttpStatus::Conflict, "already_open"},
     {dsp::BridgeError::Closed, HttpStatus::Conflict, "busy"},
     {dsp::BridgeError::WrongPeer, HttpStatus::Conflict, "busy"},
     {dsp::BridgeError::Busy, HttpStatus::Conflict, "busy"}});

/// Both endpoints over one fake bridge.
// uses-cert: stamp GOLD AF7B-C765-552F-5D04
struct Rig {
    api_test::FakeSigmaBridge bridge;
    api_test::FakeCommandGate gate;
    commands::CommandDispatcher dispatcher;
    api::DspBridgePorts ports{dispatcher, bridge, gate};
    api::DspBridgeEndpoint on{ports, api::BridgeSwitch::On};
    api::DspBridgeEndpoint off{ports, api::BridgeSwitch::Off};

    // uses-cert: stamp GOLD 8A0E-63BA-0B5D-EBF2
    boot::HttpResponse open(const char* body)
    {
        return on.handle(requestOf(HttpMethod::Post, body));
    }

    // uses-cert: stamp GOLD 16EC-2CFD-C313-2C68
    boot::HttpResponse close()
    {
        return off.handle(requestOf(HttpMethod::Post));
    }
};

// uses-cert: stamp GOLD 97C2-DA58-C5DE-E6F5
void expectRefusal(const Refused& wanted)
{
    Rig rig;
    rig.bridge.refusal = wanted.error;

    const auto response = rig.open(kPeer);

    EXPECT_EQ(response.status, wanted.status) << wanted.reason;
    EXPECT_EQ(response.body, std::string(R"({"status":"error","reason":")") +
                                 wanted.reason + "\"}");
}

}  // namespace

// uses-cert: stamp GOLD E2B0-79E4-9651-5CB0
TEST(DspBridgeApi, OnOpensForThePeerAndTheParametersOnly)
{
    Rig rig;
    const auto response = rig.open(kPeer);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, R"({"status":"on"})");
    ASSERT_EQ(rig.bridge.openings.size(), 1U);
    EXPECT_EQ(rig.bridge.openings.front().peer,
              *dsp::parseIpv4("192.168.1.20"));
    EXPECT_EQ(rig.bridge.openings.front().scope,
              dsp::BridgeScope::Parameters);
    EXPECT_EQ(rig.gate.asked, commands::CommandId::BridgeOpen);
}

// uses-cert: stamp GOLD 2E34-9C5E-EB84-4941
TEST(DspBridgeApi, OffClosesAndAClosedBridgeIsNoError)
{
    Rig rig;
    EXPECT_EQ(rig.close().body, R"({"status":"off"})");
    EXPECT_EQ(rig.close().status, HttpStatus::Ok);
    EXPECT_EQ(rig.bridge.closings, 2);
    EXPECT_TRUE(rig.bridge.openings.empty());
    EXPECT_EQ(rig.gate.asked, commands::CommandId::BridgeClose);
}

// uses-cert: stamp GOLD A174-F0D9-152D-D6F9
TEST(DspBridgeApi, ABodyWithoutAHostAddressOpensNothing)
{
    Rig rig;
    for (const char* body : kBadPeers) {
        const auto response = rig.open(body);
        EXPECT_EQ(response.body,
                  R"({"status":"error","reason":"missing_field"})") << body;
    }
    EXPECT_EQ(rig.open("x").body,
              R"({"status":"error","reason":"invalid_json"})");
    EXPECT_TRUE(rig.bridge.openings.empty());
}

// uses-cert: stamp GOLD 3C9B-9A2D-7342-AC57
TEST(DspBridgeApi, EveryRefusalOfTheBridgeHasItsAnswer)
{
    for (const Refused& wanted : kRefusals) {
        expectRefusal(wanted);
    }
}

// uses-cert: stamp GOLD C8E2-4782-9EE4-53C8
TEST(DspBridgeApi, ARefusedCommandAndAGetReachNoBridge)
{
    Rig rig;
    api_test::expectNotServed(rig.on, HttpMethod::Get);
    api_test::expectNotServed(rig.off, HttpMethod::Get);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.open(kPeer));
    api_test::expectForbidden(rig.close());
    EXPECT_TRUE(rig.bridge.openings.empty());
    EXPECT_EQ(rig.bridge.closings, 0);
}
