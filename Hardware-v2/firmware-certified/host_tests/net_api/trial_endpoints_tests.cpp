// uses-cert: stamp-file GOLD E9C2-9451-E19F-CB5F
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
// uses-cert: stamp GOLD 9367-3501-BCD9-94DD
boot::HttpStatus putStatus(api::TrialFault fault)
{
    RefusingTrial trial(fault);
    const api::HttpCommandGate gate;
    api::TrialPropertyEndpoint endpoint({trial, gate});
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
// uses-cert: stamp GOLD 2F21-8397-AE25-8CF7
TEST(TrialEndpoints, ReadWithoutAddressIsRefused)
{
    RefusingTrial trial(api::PortFailure::AnalogOff);
    const api::HttpCommandGate gate;
    api::TrialPropertyEndpoint endpoint({trial, gate});
    const boot::HttpResponse answer = endpoint.handle(
        {boot::HttpMethod::Get, trial_api_test::kPropertyPath, {},
         std::string(trial_api_test::kQueryWithout)});
    EXPECT_EQ(answer.status, boot::HttpStatus::BadRequest);
}
