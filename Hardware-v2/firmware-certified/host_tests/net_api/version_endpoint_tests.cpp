// uses-cert: stamp-file GOLD 97AD-D493-4FA1-6BE6
/// @file
/// GET /api/system/version over fake ports.
#include <gtest/gtest.h>

#include <string>

#include "api/version_endpoint.hpp"
#include "endpoint_test_support.hpp"
#include "fake_running_image.hpp"

namespace {

using api::PortDomain;
using api::PortFailure;
using boot::HttpMethod;

/// The features of every route table, as the answer lists them.
constexpr std::string_view kFeatureList =
    R"("features":["tuner","stations","audio","diag","analog","wifi",)"
    R"("system","timer","clock","radio_tools","dsp","bluetooth","page",)"
    R"("update"]})";

// uses-cert: stamp GOLD 56D4-D706-6D6B-733F
struct Rig {
    api_test::FakeRunningImage image;
    api_test::FakeStationAddress station;
    api_test::FakeCommandGate gate;
    api::VersionEndpoint endpoint{{image, station, gate}};

    // uses-cert: stamp GOLD CB1E-A972-0BB4-9DAD
    boot::HttpResponse get()
    {
        return endpoint.handle(api_test::requestOf(HttpMethod::Get));
    }
};

// uses-cert: stamp GOLD E2FF-E990-73B5-E0B5
std::string bodyWith(const std::string& middle)
{
    return R"({"board":"digiradio-v2","project":"digiradio_certified",)"
           R"("version":"1.2.0","sha256":")" +
           std::string(api_test::kDigestHex) + "\"," + middle +
           std::string(kFeatureList);
}

}  // namespace

// uses-cert: stamp GOLD 6A27-C147-B77C-D46B
TEST(VersionEndpoint, AnswersTheContractBody)
{
    Rig rig;

    const auto response = rig.get();

    EXPECT_EQ(response.status, boot::HttpStatus::Ok);
    EXPECT_EQ(response.body,
              bodyWith(R"("slot":"ota_0","trial":false,)"
                       R"("ip":"192.168.1.20",)"));
    EXPECT_EQ(rig.gate.asked, commands::CommandId::Status);
}

// uses-cert: stamp GOLD D798-2188-8559-08CD
TEST(VersionEndpoint, SaysTheSlotAndTheTrial)
{
    Rig rig;
    rig.image.answer->slot = api::BootSlot::Ota1;
    rig.image.answer->trial = api::TrialState::Trial;

    const auto response = rig.get();

    EXPECT_EQ(response.body,
              bodyWith(R"("slot":"ota_1","trial":true,)"
                       R"("ip":"192.168.1.20",)"));
}

// uses-cert: stamp GOLD F0A9-215A-0307-E6DB
TEST(VersionEndpoint, AnUnknownAddressIsNull)
{
    Rig rig;
    rig.station.answer = std::nullopt;

    const auto response = rig.get();

    EXPECT_EQ(response.body,
              bodyWith(R"("slot":"ota_0","trial":false,"ip":null,)"));
}

// uses-cert: stamp GOLD 9831-1564-5DDB-E397
TEST(VersionEndpoint, AFailedPortAnswersItsFailure)
{
    for (const PortFailure failure : api_test::kAllFailures) {
        Rig image;
        image.image.answer = std::unexpected(failure);
        Rig station;
        station.station.answer = std::unexpected(failure);

        api_test::expectFailure(image.get(), PortDomain::System, failure);
        api_test::expectFailure(station.get(), PortDomain::System, failure);
    }
}

// uses-cert: stamp GOLD 8ED2-0398-8FC7-C48F
TEST(VersionEndpoint, ADeniedCommandReachesNoPort)
{
    Rig rig;
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.get());
    EXPECT_EQ(rig.image.reads.count, 0U);
    EXPECT_EQ(rig.station.reads.count, 0U);
}

// uses-cert: stamp GOLD 566D-8CB2-0D79-8E13
TEST(VersionEndpoint, OnlyGetIsServed)
{
    Rig rig;

    for (const HttpMethod method :
         {HttpMethod::Post, HttpMethod::Put, HttpMethod::Delete}) {
        api_test::expectNotServed(rig.endpoint, method);
    }
    EXPECT_EQ(rig.image.reads.count, 0U);
}
