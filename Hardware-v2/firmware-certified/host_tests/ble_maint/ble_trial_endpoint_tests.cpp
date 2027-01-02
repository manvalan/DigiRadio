// uses-cert: stamp-file GOLD 0D5F-9FA1-3BAE-F641
/// @file
/// Host tests of the route of the trial image that reads and sets the BLE
/// switch: GET, PUT, a bad mode, another method, and no secret in a body.

#include <string>

#include <gtest/gtest.h>

#include "ble_maint/ble_trial_constants.hpp"
#include "ble_maint/ble_trial_endpoint.hpp"
#include "ble_maint/ble_trial_switch.hpp"
#include "ble_maint/ephemeral_record.hpp"
#include "ble_trial_test_constants.hpp"
#include "boot/ble_status.hpp"
#include "boot/endpoint_response.hpp"
#include "fake_password_store.hpp"
#include "trial_rig.hpp"

namespace {

using boot::HttpMethod;
using boot::HttpStatus;
using ble_maint::BleTrialMode;
namespace t = ble_maint_test;

/// Password of the stored record: plainly fake, and easy to look for.
constexpr char kStoredText[] = "fake-secret-password";

}  // namespace

/// Fixture: the route over a fake store, a status cell and a clock.
// uses-cert: stamp GOLD 42F8-95F0-579A-0AD7
class TrialEndpointFixture : public ::testing::Test {
protected:
    /// Stores a record in the real store, as the password route would.
    // uses-cert: stamp GOLD 24E9-5B4D-2CCC-DD76
    void storePassword()
    {
        real_.store.hold(crypto_.recordOf(kStoredText));
    }

    /// Answers a request of the method and body.
    // uses-cert: stamp GOLD 6A1D-0F3A-ADDE-6F70
    boot::HttpResponse ask(HttpMethod method, const std::string& body)
    {
        return endpoint_.handle(boot::HttpRequest{
            method, ble_maint::kBleTrialPath, body});
    }

    /// Answers a GET.
    // uses-cert: stamp GOLD F9B6-9406-A19E-6BF0
    boot::HttpResponse get() { return ask(HttpMethod::Get, ""); }

    t::TrialRealStore real_;
    t::TrialCrypto crypto_;
    t::FakeClock clock_;
    ble_maint::BleTrialSwitch trial_;
    boot::BleStatusCell status_;
    ble_maint::EphemeralRecord ephemeral_{crypto_.factory, crypto_.random};
    ble_maint::BleTrialEndpoint endpoint_{ble_maint::TrialEndpointParts{
        trial_, real_.store, status_, clock_, ephemeral_}};
};

// uses-cert: stamp GOLD 1CBA-93E5-7899-0131
TEST_F(TrialEndpointFixture, GetTellsTheModeThePasswordAndTheBle)
{
    status_.set(boot::BleStatus::Running);

    const auto answer = get();

    EXPECT_EQ(answer.status, HttpStatus::Ok);
    EXPECT_EQ(answer.body, t::kNormalAbsentRunning);
}

// uses-cert: stamp GOLD 77B3-52DC-9B9E-2955
TEST_F(TrialEndpointFixture, GetTellsAStoredPassword)
{
    storePassword();
    status_.set(boot::BleStatus::NoPassword);

    EXPECT_EQ(get().body, t::kNormalPresentNoPassword);
}

// uses-cert: stamp GOLD 84C3-740D-E28C-FBF5
TEST_F(TrialEndpointFixture, PutSetsTheModeAndAnswersTheNewState)
{
    storePassword();
    status_.set(boot::BleStatus::Running);

    const auto answer = ask(HttpMethod::Put, t::kPutOff);

    EXPECT_EQ(answer.status, HttpStatus::Ok);
    EXPECT_EQ(answer.body, t::kOffPresentRunning);
    EXPECT_EQ(trial_.mode(clock_.now()), BleTrialMode::Off);
}

// uses-cert: stamp GOLD 5566-E4AC-8AB9-5F10
TEST_F(TrialEndpointFixture, PutOnIsReadBackByGet)
{
    ask(HttpMethod::Put, t::kPutOn);

    EXPECT_EQ(get().body, t::kOnAbsentNotStarted);
}

// uses-cert: stamp GOLD 7578-BF3D-3F36-33D4
TEST_F(TrialEndpointFixture, OffSetByPutEndsAtTheLimit)
{
    clock_.setUptime(t::kSetAt);
    ask(HttpMethod::Put, t::kPutOff);
    clock_.setUptime(t::kSetAt + t::kApprovedOffLimit);
    status_.set(boot::BleStatus::Running);

    EXPECT_EQ(get().body, t::kNormalAbsentRunning);
}

// uses-cert: stamp GOLD D6B2-AE87-A27D-77EB
TEST_F(TrialEndpointFixture, AnUnknownModeIsABadRequestAndChangesNothing)
{
    ask(HttpMethod::Put, t::kPutOn);

    for (const char* body : {t::kPutUpper, t::kPutNoMode, t::kPutNotJson}) {
        const auto answer = ask(HttpMethod::Put, body);
        EXPECT_EQ(answer.status, HttpStatus::BadRequest) << body;
        EXPECT_EQ(answer.body, t::kBadModeBody) << body;
    }
    EXPECT_EQ(trial_.mode(clock_.now()), BleTrialMode::On);
}

// uses-cert: stamp GOLD D508-D2BB-41ED-7CA3
TEST_F(TrialEndpointFixture, AnotherMethodIsNotServedAndChangesNothing)
{
    const auto refused = boot::notServedResponse();

    for (const HttpMethod method : {HttpMethod::Post, HttpMethod::Delete}) {
        const auto answer = ask(method, t::kPutOff);
        EXPECT_EQ(answer.status, refused.status);
        EXPECT_EQ(answer.body, refused.body);
    }
    EXPECT_EQ(trial_.mode(clock_.now()), BleTrialMode::Normal);
}

// uses-cert: stamp GOLD DCBC-B717-3C0A-0232
TEST_F(TrialEndpointFixture, NoBodyHoldsThePassword)
{
    storePassword();

    for (const char* body : {t::kPutOff, t::kPutOn, t::kPutUpper}) {
        EXPECT_EQ(ask(HttpMethod::Put, body).body.find(kStoredText),
                  std::string::npos);
    }
    EXPECT_EQ(get().body.find(kStoredText), std::string::npos);
    EXPECT_EQ(real_.log.saves, 0U);
}

// uses-cert: stamp GOLD 1E9F-24C8-D8DE-50F6
TEST_F(TrialEndpointFixture, PutOnPreparesTheRandomRecordOnce)
{
    ask(HttpMethod::Put, t::kPutOn);
    ask(HttpMethod::Put, t::kPutOff);
    ask(HttpMethod::Put, t::kPutOn);

    EXPECT_NE(ephemeral_.record(), nullptr);
    EXPECT_EQ(crypto_.log.calls, 1U);
}

// uses-cert: stamp GOLD 7796-558E-351F-6B38
TEST_F(TrialEndpointFixture, PutOffAndNormalPrepareNothing)
{
    ask(HttpMethod::Put, t::kPutOff);

    EXPECT_EQ(ephemeral_.record(), nullptr);
    EXPECT_EQ(crypto_.log.calls, 0U);
}

// uses-cert: stamp GOLD C058-5515-7D90-98DE
TEST_F(TrialEndpointFixture, OnWhoseRecordFailsIsAnErrorAndChangesNothing)
{
    crypto_.math.fail();

    const auto answer = ask(HttpMethod::Put, t::kPutOn);

    EXPECT_EQ(answer.status, HttpStatus::InternalError);
    EXPECT_EQ(answer.body, t::kRecordFailedBody);
    EXPECT_EQ(trial_.mode(clock_.now()), BleTrialMode::Normal);
}
