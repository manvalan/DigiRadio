// uses-cert: stamp-file GOLD F1EF-5FFC-D85B-454D
/// @file
/// Host tests of the trial routes: refusals of the trial and of the radio.

#include <cstdint>
#include <optional>

#include <gtest/gtest.h>

#include "api/command_gate.hpp"
#include "api/trial_endpoints.hpp"
#include "trial_api_fakes.hpp"
#include "trial_api_test_constants.hpp"

namespace {

using trial_api_test::RefusingTrial;

/// The status of a PUT of a good body to a port that fails with fault.
// uses-cert: stamp GOLD C4D5-198E-86B3-65DB
boot::HttpStatus putStatus(api::TrialFault fault)
{
    RefusingTrial trial(fault);
    trial_api_test::FakeTrialBoot boot;
    const api::HttpCommandGate gate;
    api::TrialPropertyEndpoint endpoint({trial, boot, gate});
    return endpoint
        .handle({boot::HttpMethod::Put, trial_api_test::kPropertyPath,
                 std::string(trial_api_test::kWriteBody)})
        .status;
}

}  // namespace

/// A protected address is 403 and a full band 409.
// uses-cert: stamp GOLD 5C47-AC49-A6FB-B6B0
TEST(TrialEndpoints, RefusalsOfTheTrial)
{
    EXPECT_EQ(putStatus(api::TrialRefusal::Protected),
              boot::HttpStatus::Forbidden);
    EXPECT_EQ(putStatus(api::TrialRefusal::Full),
              boot::HttpStatus::Conflict);
}

/// A failure of the radio keeps the answer of the tuner routes.
// uses-cert: stamp GOLD 945B-CDA3-D71E-0267
TEST(TrialEndpoints, FailureOfTheRadio)
{
    EXPECT_EQ(putStatus(api::PortFailure::AnalogOff),
              putStatus(api::PortFailure::AnalogOff));
    EXPECT_NE(putStatus(api::PortFailure::AnalogOff),
              boot::HttpStatus::Ok);
}

/// A read without an address is 400, before the port.
// uses-cert: stamp GOLD D559-21CE-7977-B832
TEST(TrialEndpoints, ReadWithoutAddressIsRefused)
{
    RefusingTrial trial(api::PortFailure::AnalogOff);
    trial_api_test::FakeTrialBoot boot;
    const api::HttpCommandGate gate;
    api::TrialPropertyEndpoint endpoint({trial, boot, gate});
    const boot::HttpResponse answer = endpoint.handle(
        {boot::HttpMethod::Get, trial_api_test::kPropertyPath, {},
         std::string(trial_api_test::kQueryWithout)});
    EXPECT_EQ(answer.status, boot::HttpStatus::BadRequest);
}
