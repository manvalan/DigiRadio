// uses-cert: stamp-file GOLD 35A5-745B-048C-50E6
/// @file
/// Host tests of the trial routes of POWER_UP and of the DAB injection:
/// bodies, answers, gates, refusals, and the state and the factory that
/// see them.

#include <string>

#include <gtest/gtest.h>

#include "api/trial_boot_codec.hpp"
#include "api/trial_boot_endpoints.hpp"
#include "endpoint_test_support.hpp"
#include "trial_api_fakes.hpp"
#include "trial_api_test_constants.hpp"
#include "trial_boot_test_constants.hpp"

namespace {

namespace tb = trial_boot_test;

/// The ports over fakes and a gate the test sets.
// uses-cert: stamp GOLD AE6E-2EB5-8330-E642
struct BootRig {
    /// The gate, which keeps the command asked.
    api_test::FakeCommandGate gate;
    /// A property port that fails.
    trial_api_test::RefusingTrial trial{api::PortFailure::AnalogOff};
    /// POWER_UP and the injection.
    trial_api_test::FakeTrialBoot boot;
    /// What the endpoints use.
    api::TrialPorts ports{trial, boot, gate};
};

/// A request with a body.
// uses-cert: stamp GOLD A53F-FD42-91D9-2E34
boot::HttpRequest requestOf(boot::HttpMethod method, const char* path,
                            std::string_view body)
{
    return {method, path, std::string(body)};
}

/// A view with every factory value, a pending IBIAS and its fallback.
// uses-cert: stamp GOLD A880-4132-5D19-8ED6
api::TrialPowerUpView fullView()
{
    api::TrialPowerUpView view;
    view.factory = {tb::kIbias, tb::kIbiasRun, tb::kTrim, tb::kTrSize,
                    tb::kArg9};
    view.pending.ibias = tb::kTrialIbias;
    view.fallback = api::TrialPowerUpFailure{view.pending, tb::kTimeout};
    return view;
}

/// The answer of a refused route and the command the gate was asked.
// uses-cert: stamp GOLD 6F0A-FB6C-6EB6-BE4B
void expectRefused(const boot::HttpResponse& answer,
                   const api_test::FakeCommandGate& gate,
                   commands::CommandId command)
{
    EXPECT_EQ(answer.status, boot::HttpStatus::Forbidden);
    EXPECT_EQ(gate.asked, command);
}

}  // namespace

/// A subset of the values is read, the others stay empty.
// uses-cert: stamp GOLD 168D-BF5F-D0F3-76C6
TEST(TrialBootCodec, ReadsASubset)
{
    const auto values = api::parseTrialPowerUp(tb::kSubsetBody);
    ASSERT_TRUE(values.has_value());
    EXPECT_EQ(values->ctun, tb::kCtun);
    EXPECT_EQ(values->trSize, tb::kTrSize);
    EXPECT_FALSE(values->ibias || values->ibiasRun || values->arg9);
}

/// A value that is not a byte refuses the whole body.
// uses-cert: stamp GOLD 3F16-6750-F655-1CDF
TEST(TrialBootCodec, RefusesWhatIsNotAByte)
{
    EXPECT_FALSE(api::parseTrialPowerUp(tb::kPastByteBody));
    EXPECT_FALSE(api::parseTrialPowerUp(tb::kTextBody));
    EXPECT_FALSE(api::parseTrialPowerUp(tb::kNegativeBody));
    EXPECT_FALSE(api::parseTrialPowerUp(tb::kNotJson));
}

/// The injection is read by name; any other name is refused.
// uses-cert: stamp GOLD 9396-538D-1D62-7704
TEST(TrialBootCodec, ReadsTheInjection)
{
    EXPECT_EQ(api::parseTrialInjection(tb::kLowBody),
              api::TrialInjectionMode::Low);
    EXPECT_EQ(api::parseTrialInjection(tb::kAutoBody),
              api::TrialInjectionMode::Automatic);
    EXPECT_FALSE(api::parseTrialInjection(tb::kUnknownModeBody));
    EXPECT_FALSE(api::parseTrialInjection(tb::kNotJson));
    EXPECT_EQ(api::serializeTrialInjection(api::TrialInjectionMode::High),
              tb::kHighAnswer);
}

/// The answer has the factory, the next, the pending and the fallback.
// uses-cert: stamp GOLD A204-6055-8384-9D94
TEST(TrialBootCodec, AnswersTheView)
{
    EXPECT_EQ(api::serializeTrialPowerUp(fullView()), tb::kViewAnswer);
    EXPECT_EQ(api::serializeTrialPowerUp({}), tb::kEmptyViewAnswer);
}

/// GET answers the view of the port.
// uses-cert: stamp GOLD 02E0-C8F3-5018-07A8
TEST(TrialPowerUpRoute, ReadsTheView)
{
    BootRig rig;
    rig.boot.view = fullView();
    api::TrialPowerUpEndpoint endpoint(rig.ports);
    const boot::HttpResponse answer = endpoint.handle(
        requestOf(boot::HttpMethod::Get, tb::kPowerUpPath, {}));
    EXPECT_EQ(answer.status, boot::HttpStatus::Ok);
    EXPECT_EQ(answer.body, tb::kViewAnswer);
}

/// PUT hands the values read to the port.
// uses-cert: stamp GOLD 274B-624B-7C1F-5DEE
TEST(TrialPowerUpRoute, AdoptsTheValues)
{
    BootRig rig;
    api::TrialPowerUpEndpoint endpoint(rig.ports);
    const boot::HttpResponse answer = endpoint.handle(
        requestOf(boot::HttpMethod::Put, tb::kPowerUpPath, tb::kSubsetBody));
    EXPECT_EQ(answer.status, boot::HttpStatus::Ok);
    ASSERT_TRUE(rig.boot.adopted.has_value());
    EXPECT_EQ(rig.boot.adopted->ctun, tb::kCtun);
}

/// A bad body and a value out of the range of the chip are 400.
// uses-cert: stamp GOLD B2F6-9078-3369-2CB9
TEST(TrialPowerUpRoute, RefusesBadValues)
{
    BootRig rig;
    api::TrialPowerUpEndpoint endpoint(rig.ports);
    const boot::HttpResponse bad = endpoint.handle(
        requestOf(boot::HttpMethod::Put, tb::kPowerUpPath, tb::kTextBody));
    EXPECT_EQ(bad.status, boot::HttpStatus::BadRequest);
    EXPECT_NE(bad.body.find(tb::kBadBody), std::string::npos);
    rig.boot.adoption =
        std::unexpected(api::TrialPowerUpRefusal::OutOfRange);
    const boot::HttpResponse out = endpoint.handle(
        requestOf(boot::HttpMethod::Put, tb::kPowerUpPath, tb::kSubsetBody));
    EXPECT_EQ(out.status, boot::HttpStatus::BadRequest);
    EXPECT_NE(out.body.find(tb::kOutOfRange), std::string::npos);
}

/// PUT asks the gate of the calibration, GET that of a read.
// uses-cert: stamp GOLD 4A89-5B5E-D213-E4C1
TEST(TrialPowerUpRoute, Gates)
{
    BootRig rig;
    rig.gate.answer = commands::Verdict::Denied;
    api::TrialPowerUpEndpoint endpoint(rig.ports);
    expectRefused(endpoint.handle(requestOf(boot::HttpMethod::Put,
                                            tb::kPowerUpPath,
                                            tb::kSubsetBody)),
                  rig.gate, commands::CommandId::RadioCalibrate);
    EXPECT_FALSE(rig.boot.adopted.has_value());
    expectRefused(endpoint.handle(requestOf(boot::HttpMethod::Get,
                                            tb::kPowerUpPath, {})),
                  rig.gate, commands::CommandId::RadioRead);
}

/// PUT chooses the injection and GET reads it back.
// uses-cert: stamp GOLD 2FFB-D26A-5963-7F45
TEST(TrialInjectionRoute, ChoosesAndReads)
{
    BootRig rig;
    api::TrialInjectionEndpoint endpoint(rig.ports);
    const boot::HttpResponse chosen = endpoint.handle(requestOf(
        boot::HttpMethod::Put, tb::kInjectionPath, tb::kLowBody));
    EXPECT_EQ(chosen.status, boot::HttpStatus::Ok);
    EXPECT_EQ(rig.boot.mode, api::TrialInjectionMode::Low);
    EXPECT_EQ(endpoint
                  .handle(requestOf(boot::HttpMethod::Get,
                                    tb::kInjectionPath, {}))
                  .body,
              tb::kLowAnswer);
}

/// An unknown injection is 400 and changes nothing.
// uses-cert: stamp GOLD 0540-B4D1-6E87-C5ED
TEST(TrialInjectionRoute, RefusesAnUnknownMode)
{
    BootRig rig;
    rig.boot.mode = api::TrialInjectionMode::High;
    api::TrialInjectionEndpoint endpoint(rig.ports);
    EXPECT_EQ(endpoint
                  .handle(requestOf(boot::HttpMethod::Put,
                                    tb::kInjectionPath,
                                    tb::kUnknownModeBody))
                  .status,
              boot::HttpStatus::BadRequest);
    EXPECT_EQ(rig.boot.mode, api::TrialInjectionMode::High);
}

/// PUT asks the gate of the calibration, GET that of a read.
// uses-cert: stamp GOLD F2CC-CAE3-C57F-4EBB
TEST(TrialInjectionRoute, Gates)
{
    BootRig rig;
    rig.gate.answer = commands::Verdict::Denied;
    api::TrialInjectionEndpoint endpoint(rig.ports);
    expectRefused(endpoint.handle(requestOf(boot::HttpMethod::Put,
                                            tb::kInjectionPath,
                                            tb::kLowBody)),
                  rig.gate, commands::CommandId::RadioCalibrate);
    EXPECT_EQ(rig.boot.mode, api::TrialInjectionMode::Automatic);
    expectRefused(endpoint.handle(requestOf(boot::HttpMethod::Get,
                                            tb::kInjectionPath, {})),
                  rig.gate, commands::CommandId::RadioRead);
}

/// The state shows the fallback of POWER_UP.
// uses-cert: stamp GOLD 1BF2-F074-F326-A8C6
TEST(TrialStateRoute, ShowsTheFallback)
{
    BootRig rig;
    rig.boot.view = fullView();
    api::TrialStateEndpoint endpoint(rig.ports);
    const boot::HttpResponse answer = endpoint.handle(
        requestOf(boot::HttpMethod::Get, tb::kStatePath, {}));
    EXPECT_NE(answer.body.find(tb::kFallbackOn), std::string::npos);
}

/// The return to the factory clears POWER_UP and the injection too, and
/// a refused one clears nothing.
// uses-cert: stamp GOLD F77D-4427-4F51-788F
TEST(TrialFactoryRoute, ClearsTheBoot)
{
    BootRig rig;
    api::TrialFactoryEndpoint endpoint(rig.ports);
    const auto post = requestOf(boot::HttpMethod::Post,
                                trial_api_test::kFactoryPath, {});
    (void)endpoint.handle(post);
    EXPECT_EQ(rig.boot.clears, 1);
    rig.gate.answer = commands::Verdict::Denied;
    (void)endpoint.handle(post);
    EXPECT_EQ(rig.boot.clears, 1);
}
