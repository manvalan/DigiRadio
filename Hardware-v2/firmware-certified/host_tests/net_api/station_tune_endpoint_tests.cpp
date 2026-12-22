// uses-cert: stamp-file GOLD 84FC-DD15-9C81-88C7
/// @file
/// The recall of a saved station over a fake store and fake ports.

#include <array>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "api/station_tune_endpoint.hpp"
#include "endpoint_test_support.hpp"
#include "fake_last_station.hpp"
#include "fake_station_store.hpp"
#include "fake_stored_audio_profile.hpp"
#include "fake_tuner_control.hpp"
#include "station_test_values.hpp"

namespace {

using api::PortFailure;
using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

constexpr std::string_view kFirst = R"({"index":0})";
constexpr std::string_view kSecond = R"({"index":1})";
constexpr std::string_view kBeyond = R"({"index":2})";

/// One failure of the tuner with the answer it gets.
// uses-cert: stamp GOLD C54A-C013-436B-0E2A
struct RecallRow {
    PortFailure failure;
    HttpStatus status;
    std::string_view reason;
};

constexpr auto kRecallRows = std::to_array<RecallRow>({
    {PortFailure::Unavailable, HttpStatus::ServiceUnavailable,
     "unavailable"},
    {PortFailure::AnalogOff, HttpStatus::ServiceUnavailable, "analog_off"},
    {PortFailure::NotBooted, HttpStatus::Conflict, "not_booted"},
    {PortFailure::Timeout, HttpStatus::InternalError, "tune_failed"},
    {PortFailure::Rejected, HttpStatus::InternalError, "tune_failed"},
    {PortFailure::NotFound, HttpStatus::InternalError, "tune_failed"},
    {PortFailure::StoreFailed, HttpStatus::InternalError, "store_failed"},
    {PortFailure::Busy, HttpStatus::Conflict, "busy"},
    {PortFailure::NotAvailable, HttpStatus::InternalError, "tune_failed"},
    {PortFailure::TuneFailed, HttpStatus::InternalError, "tune_failed"},
});

static_assert(kRecallRows.size() == api_test::kAllFailures.size());

/// The answer that reports a reason.
// uses-cert: stamp GOLD FA48-1926-2964-9EFA
std::string errorBody(std::string_view reason)
{
    return R"({"status":"error","reason":")" + std::string(reason) + R"("})";
}

/// The fakes and the endpoint over them; the store holds an FM station and
/// then a DAB one.
// uses-cert: stamp GOLD EE6F-9DAE-E537-2B55
class StationTuneTest : public ::testing::Test {
protected:
    api_test::FakeStationStore store;
    api_test::FakeTunerControl tuner;
    api_test::FakeStoredAudioProfile profile;
    api_test::FakeLastStation last;
    api_test::FakeCommandGate gate;
    api::StationRecaller recaller{tuner, profile, last};
    api::StationTuneEndpoint endpoint{store, recaller, gate};

    // uses-cert: stamp GOLD B0F5-C1A5-2346-6E06
    void SetUp() override
    {
        store.stations = {api_test::jazzStation(), api_test::bbcStation()};
    }

    /// The answer to a POST.
    // uses-cert: stamp GOLD DF05-81E2-0BD7-91CB
    boot::HttpResponse post(std::string_view body)
    {
        const std::string text(body);
        return endpoint.handle(requestOf(HttpMethod::Post, text));
    }

    /// An answer with a status and a reason, with no recall port asked.
    // uses-cert: stamp GOLD BDCA-D365-AEA2-DABB
    void expectUntouched(const boot::HttpResponse &response,
                         HttpStatus status, std::string_view reason) const
    {
        EXPECT_EQ(response.status, status);
        EXPECT_EQ(response.body, errorBody(reason));
        expectNoRecall();
    }

    /// No port of the recall was asked.
    // uses-cert: stamp GOLD 0549-2D03-15D1-5675
    void expectNoRecall() const
    {
        EXPECT_EQ(tuner.calls.mutations, 0U);
        expectNothingKept();
    }

    /// Neither the profile nor the last station was asked.
    // uses-cert: stamp GOLD AF88-AA4E-E5E2-F7E6
    void expectNothingKept() const
    {
        EXPECT_EQ(profile.reapplications, 0U);
        EXPECT_TRUE(last.remembered.empty());
    }

    /// A failed recall of a row, for the station of a body.
    // uses-cert: stamp GOLD 4053-0AF5-2B5A-1C28
    void expectRow(const RecallRow &row, std::string_view body)
    {
        const auto response = post(body);

        EXPECT_EQ(response.status, row.status) << row.reason;
        EXPECT_EQ(response.body, errorBody(row.reason));
    }
};

// uses-cert: stamp GOLD ABB5-7FF4-38A2-4DD7
TEST_F(StationTuneTest, AnFmStationIsTunedAndNotPlayed)
{
    const auto response = post(kFirst);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, R"({"status":"tuned"})");
    EXPECT_EQ(gate.asked, commands::CommandId::RadioControl);
    ASSERT_TRUE(tuner.calls.tune.has_value());
    EXPECT_EQ(tuner.calls.tune->frequencyKhz, api_test::kJazzKhz);
    EXPECT_FALSE(tuner.calls.play.has_value());
    EXPECT_EQ(store.calls.mutations, 0U);
}

// uses-cert: stamp GOLD A1A8-0792-A040-B237
TEST_F(StationTuneTest, ADabStationIsTunedThenPlayed)
{
    const auto response = post(kSecond);

    EXPECT_EQ(response.body, R"({"status":"tuned"})");
    ASSERT_TRUE(tuner.calls.tune.has_value());
    EXPECT_EQ(tuner.calls.tune->freqIndex, api_test::kBbcIndex);
    ASSERT_TRUE(tuner.calls.play.has_value());
    EXPECT_EQ(tuner.calls.play->serviceId, api_test::kBbcService);
    EXPECT_EQ(tuner.calls.mutations, 2U);
}

// uses-cert: stamp GOLD D4FC-C24A-C07D-F99F
TEST_F(StationTuneTest, ADabStationWithoutItsServiceIsOnlyTuned)
{
    store.stations = {*svc::Station::dab(
        {api_test::channelOf(api_test::kBbcIndex), std::nullopt,
         std::nullopt},
        *svc::StationName::make("Mux"))};

    const auto response = post(kFirst);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(tuner.calls.mutations, 1U);
    EXPECT_FALSE(tuner.calls.play.has_value());
}

// uses-cert: stamp GOLD 335D-F22D-B6A4-0EDB
TEST_F(StationTuneTest, EveryFailedTuneHasItsRowAndPlaysNothing)
{
    for (const RecallRow &row : kRecallRows) {
        tuner.failure = row.failure;
        expectRow(row, kSecond);
    }
    EXPECT_FALSE(tuner.calls.play.has_value());
    expectNothingKept();
}

// uses-cert: stamp GOLD A532-5FDD-0A9A-8917
TEST_F(StationTuneTest, EveryFailedPlayHasItsRow)
{
    for (const RecallRow &row : kRecallRows) {
        tuner.playFailure = row.failure;
        expectRow(row, kSecond);
    }
    EXPECT_TRUE(tuner.calls.play.has_value());
    expectNothingKept();
}

// uses-cert: stamp GOLD 1E11-7A2C-0EA5-7C03
TEST_F(StationTuneTest, ASuccessReappliesThenRemembersTheStation)
{
    const auto response = post(kSecond);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, R"({"status":"tuned"})");
    EXPECT_EQ(profile.reapplications, 1U);
    ASSERT_EQ(last.remembered.size(), 1U);
    EXPECT_EQ(last.remembered.front(), store.stations[1].tuneTarget());
}

// uses-cert: stamp GOLD 9921-B90D-548A-998C
TEST_F(StationTuneTest, EveryFailedProfileIsAudioFailedAndRemembersNothing)
{
    for (const PortFailure failure : api_test::kAllFailures) {
        profile.failure = failure;
        expectRow({failure, HttpStatus::InternalError, "audio_failed"},
                  kFirst);
    }
    EXPECT_TRUE(last.remembered.empty());
}

// uses-cert: stamp GOLD 6E22-385E-0EF6-7D56
TEST_F(StationTuneTest, ARefusedMemoryIsStoreFailed)
{
    last.failure = svc::PlaybackError::OutOfRange;

    const auto response = post(kFirst);

    EXPECT_EQ(response.status, HttpStatus::InternalError);
    EXPECT_EQ(response.body, errorBody("store_failed"));
    EXPECT_EQ(last.remembered.size(), 1U);
}

// uses-cert: stamp GOLD C6C7-C895-4C84-E3DF
TEST_F(StationTuneTest, AnIndexBeyondTheListIsNotFound)
{
    expectUntouched(post(kBeyond), HttpStatus::NotFound, "not_found");
}

// uses-cert: stamp GOLD 6B09-7ACD-489D-6494
TEST_F(StationTuneTest, BadBodiesNeverReachTheTuner)
{
    for (const std::string_view body : {"nonsense", "{}"}) {
        expectUntouched(post(body), HttpStatus::BadRequest, "missing_field");
    }
}

// uses-cert: stamp GOLD D309-9887-4C7B-BA9A
TEST_F(StationTuneTest, AListNotLoadedYetIsUnavailable)
{
    store.saved = svc::StationListCondition::NotLoaded;

    expectUntouched(post(kFirst), HttpStatus::ServiceUnavailable,
                    "unavailable");
    EXPECT_EQ(store.calls.reads, 0U);
}

// uses-cert: stamp GOLD 48E2-CF34-3F6A-EB6E
TEST_F(StationTuneTest, AnUnreadableListIsSaidSo)
{
    store.saved = svc::StationListCondition::Unreadable;

    expectUntouched(post(kFirst), HttpStatus::ServiceUnavailable,
                    "stations_unreadable");
    EXPECT_EQ(store.calls.reads, 0U);
}

// uses-cert: stamp GOLD 30B0-260A-3F8D-C843
TEST_F(StationTuneTest, ADeniedCommandReachesNothing)
{
    gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(post(kFirst));
    expectNoRecall();
    EXPECT_EQ(store.calls.reads, 0U);
}

// uses-cert: stamp GOLD F858-FAC4-797E-76EE
TEST_F(StationTuneTest, OtherMethodsAreNotServed)
{
    api_test::expectNotServed(endpoint, HttpMethod::Get);

    expectNoRecall();
    EXPECT_EQ(store.calls.reads, 0U);
}

}  // namespace
