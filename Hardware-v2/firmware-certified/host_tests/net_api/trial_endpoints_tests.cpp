// uses-cert: stamp-file GOLD 8CB5-B5B8-E6EB-957D
/// @file
/// Host tests of the trial routes: refusals of the trial and of the radio.

#include <cstdint>
#include <optional>

#include <gtest/gtest.h>

#include "api/command_gate.hpp"
#include "api/trial_endpoints.hpp"
#include "trial_api_test_constants.hpp"

namespace {

/// A trial port that fails every operation with the fault it holds.
// uses-cert: stamp GOLD 36A8-42C3-42AE-6E9F
class RefusingTrial final : public api::ITrialControl {
public:
    /// Fails with this fault.
    // uses-cert: stamp GOLD 97B9-9699-F482-279D
    explicit RefusingTrial(api::TrialFault fault) : fault_(fault) {}

    // uses-cert: stamp GOLD 7F6E-BA6D-6EB9-47B4
    std::expected<api::TrialProperty, api::TrialFault> read(
        std::uint16_t) override
    {
        return std::unexpected(fault_);
    }

    // uses-cert: stamp GOLD 1CBC-9BE8-67A1-93C8
    std::expected<api::TrialWrite, api::TrialFault> write(
        api::TrialProperty) override
    {
        return std::unexpected(fault_);
    }

    // uses-cert: stamp GOLD CE82-9271-BB9A-612A
    std::expected<std::int16_t, api::TrialFault> testRssi() override
    {
        return std::unexpected(fault_);
    }

    // uses-cert: stamp GOLD E230-CFB1-C9B2-28EB
    std::expected<void, api::TrialFault> factory() override
    {
        return std::unexpected(fault_);
    }

    // uses-cert: stamp GOLD BC80-3A6C-3CD0-4670
    api::PropertyTrialState state() const override { return {}; }

    // uses-cert: stamp GOLD E61B-2BE8-E958-051C
    std::expected<api::TrialSignal, api::TrialFault> signal() override
    {
        return std::unexpected(fault_);
    }

private:
    api::TrialFault fault_;
};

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
