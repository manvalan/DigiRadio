// uses-cert: stamp-file GOLD EF52-04E8-4AA1-75E0
/// @file
/// GET /api/tuner/status and GET /api/tuner/services.

#include <gtest/gtest.h>

#include "api/tuner_codec.hpp"
#include "api/tuner_query_endpoints.hpp"
#include "api_test_constants.hpp"
#include "endpoint_test_support.hpp"
#include "fake_tuner_control.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;

/// The fakes and the two endpoints over them.
// uses-cert: stamp GOLD 56E1-B905-4E56-BF6D
class TunerQueryEndpointTest : public ::testing::Test {
protected:
    api_test::FakeTunerControl tuner;
    api_test::FakeCommandGate gate;
    api::TunerStatusEndpoint status{tuner, gate};
    api::TunerServicesEndpoint services{tuner, gate};
};

/// The status is the JSON of the codec, read once and changing nothing.
// uses-cert: stamp GOLD A0F1-2712-C262-6630
TEST_F(TunerQueryEndpointTest, StatusAnswersTheStateOfThePort)
{
    tuner.view.booted = true;
    tuner.view.volume = api_test::kVolume;

    const auto response = status.handle(requestOf(HttpMethod::Get));

    EXPECT_EQ(response.status, boot::HttpStatus::Ok);
    EXPECT_EQ(response.body, api::serializeTunerStatus(tuner.view));
    EXPECT_EQ(gate.asked, commands::CommandId::RadioRead);
    EXPECT_EQ(tuner.calls.reads, 1U);
    EXPECT_EQ(tuner.calls.mutations, 0U);
}

/// The services are the list of the port, read once and changing nothing.
// uses-cert: stamp GOLD 7A6F-35BA-0935-22A3
TEST_F(TunerQueryEndpointTest, ServicesAnswersTheListOfThePort)
{
    tuner.list = {{api_test::kListedService, api_test::kListedComponent,
                   "Radio"}};

    const auto response = services.handle(requestOf(HttpMethod::Get));

    EXPECT_EQ(response.status, boot::HttpStatus::Ok);
    EXPECT_EQ(response.body, api::serializeServices(tuner.list));
    EXPECT_EQ(gate.asked, commands::CommandId::RadioRead);
    EXPECT_EQ(tuner.calls.reads, 1U);
    EXPECT_EQ(tuner.calls.mutations, 0U);
}

/// Every failure of the port has its row, for both queries.
// uses-cert: stamp GOLD 8F8B-EEE2-31AE-8D16
TEST_F(TunerQueryEndpointTest, EveryPortFailureIsAnswered)
{
    for (const api::PortFailure failure : api_test::kAllFailures) {
        tuner.failure = failure;

        api_test::expectFailure(status.handle(requestOf(HttpMethod::Get)),
                                api::PortDomain::TunerStatus, failure);
        api_test::expectFailure(services.handle(requestOf(HttpMethod::Get)),
                                api::PortDomain::Tuner, failure);
    }
    EXPECT_EQ(tuner.calls.mutations, 0U);
}

/// Only GET is served.
// uses-cert: stamp GOLD 46B6-0E00-987E-7A5A
TEST_F(TunerQueryEndpointTest, OtherMethodsAreNotServed)
{
    for (const HttpMethod method : {HttpMethod::Post, HttpMethod::Put}) {
        api_test::expectNotServed(status, method);
        api_test::expectNotServed(services, method);
    }
    EXPECT_EQ(tuner.calls.reads, 0U);
}

/// A refused command never reaches the port.
// uses-cert: stamp GOLD E454-808B-25DE-125E
TEST_F(TunerQueryEndpointTest, DeniedCommandDoesNotReachThePort)
{
    gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(status.handle(requestOf(HttpMethod::Get)));
    api_test::expectForbidden(services.handle(requestOf(HttpMethod::Get)));
    EXPECT_EQ(tuner.calls.reads, 0U);
}

}  // namespace
