// uses-cert: stamp-file GOLD 5F0F-6669-7339-3FB9
/// @file
/// The recall of a saved station over a fake store and fake ports.

#include <array>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "api/station_tune_endpoint.hpp"
#include "endpoint_test_support.hpp"
#include "fake_last_station.hpp"
#include "fake_listen_start.hpp"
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
// uses-cert: stamp GOLD A333-624A-1323-EEAC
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
// uses-cert: stamp GOLD 33F7-4BB3-2D6B-117B
std::string errorBody(std::string_view reason)
{
    return R"({"status":"error","reason":")" + std::string(reason) + R"("})";
}

/// The start of listening the recall goes through.
// uses-cert: stamp GOLD 9F18-8888-B5B8-EEED
class ListenFixture : public ::testing::Test {
protected:
    api_test::ListenWorld listen;
};

/// The fakes and the endpoint over them; the store holds an FM station and
/// then a DAB one.
// uses-cert: stamp GOLD 8227-83AD-897E-BFA5
class StationTuneTest : public ListenFixture {
protected:
    api_test::FakeStationStore store;
    api_test::FakeTunerControl tuner;
    api_test::FakeStoredAudioProfile profile;
    api_test::FakeLastStation last;
    api_test::FakeCommandGate gate;
    api::StationRecaller recaller{tuner, profile, last};
    api::StationTuneEndpoint endpoint{store, recaller, gate, listen.ports};

    // uses-cert: stamp GOLD 1EB2-CB53-BA73-52EA
    void SetUp() override
    {
        store.stations = {api_test::jazzStation(), api_test::bbcStation()};
    }

    /// The answer to a POST.
    // uses-cert: stamp GOLD F7A9-9108-1144-29EF
    boot::HttpResponse post(std::string_view body)
    {
        const std::string text(body);
        return endpoint.handle(requestOf(HttpMethod::Post, text));
    }

    /// An answer with a status and a reason, with no recall port asked.
    // uses-cert: stamp GOLD 45CE-19BC-FB3E-2F01
    void expectUntouched(const boot::HttpResponse &response,
                         HttpStatus status, std::string_view reason) const
    {
        EXPECT_EQ(response.status, status);
        EXPECT_EQ(response.body, errorBody(reason));
        expectNoRecall();
    }

    /// No port of the recall was asked.
    // uses-cert: stamp GOLD ACB3-99EC-90B5-21FA
    void expectNoRecall() const
    {
        EXPECT_EQ(tuner.calls.mutations, 0U);
        expectNothingKept();
    }

    /// Neither the profile nor the last station was asked.
    // uses-cert: stamp GOLD 02B9-95A3-929A-3733
    void expectNothingKept() const
    {
        EXPECT_EQ(profile.reapplications, 0U);
        EXPECT_TRUE(last.remembered.empty());
    }

    /// A failed recall of a row, for the station of a body.
    // uses-cert: stamp GOLD C611-EFCB-510D-5418
    void expectRow(const RecallRow &row, std::string_view body)
    {
        const auto response = post(body);

        EXPECT_EQ(response.status, row.status) << row.reason;
        EXPECT_EQ(response.body, errorBody(row.reason));
    }
};

// uses-cert: stamp GOLD E9B1-501F-EA90-49DE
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

// uses-cert: stamp GOLD D758-7ECB-FE77-D60C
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

// uses-cert: stamp GOLD 8168-8A99-B322-E11C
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

// uses-cert: stamp GOLD CC1B-6F9B-3647-4889
TEST_F(StationTuneTest, EveryFailedTuneHasItsRowAndPlaysNothing)
{
    for (const RecallRow &row : kRecallRows) {
        tuner.failure = row.failure;
        expectRow(row, kSecond);
    }
    EXPECT_FALSE(tuner.calls.play.has_value());
    expectNothingKept();
}

// uses-cert: stamp GOLD 6D0B-0B50-72B2-4A45
TEST_F(StationTuneTest, EveryFailedPlayHasItsRow)
{
    for (const RecallRow &row : kRecallRows) {
        tuner.playFailure = row.failure;
        expectRow(row, kSecond);
    }
    EXPECT_TRUE(tuner.calls.play.has_value());
    expectNothingKept();
}

// uses-cert: stamp GOLD E49C-81EA-B625-5A72
TEST_F(StationTuneTest, ASuccessReappliesThenRemembersTheStation)
{
    const auto response = post(kSecond);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, R"({"status":"tuned"})");
    EXPECT_EQ(profile.reapplications, 1U);
    ASSERT_EQ(last.remembered.size(), 1U);
    EXPECT_EQ(last.remembered.front(), store.stations[1].tuneTarget());
}

// uses-cert: stamp GOLD 231C-4B56-7959-88A5
TEST_F(StationTuneTest, EveryFailedProfileIsAudioFailedAndRemembersNothing)
{
    for (const PortFailure failure : api_test::kAllFailures) {
        profile.failure = failure;
        expectRow({failure, HttpStatus::InternalError, "audio_failed"},
                  kFirst);
    }
    EXPECT_TRUE(last.remembered.empty());
}

// uses-cert: stamp GOLD EE43-CD06-4720-86FA
TEST_F(StationTuneTest, ARefusedMemoryIsStoreFailed)
{
    last.failure = svc::PlaybackError::OutOfRange;

    const auto response = post(kFirst);

    EXPECT_EQ(response.status, HttpStatus::InternalError);
    EXPECT_EQ(response.body, errorBody("store_failed"));
    EXPECT_EQ(last.remembered.size(), 1U);
}

// uses-cert: stamp GOLD 8ECD-E593-74EB-8F29
TEST_F(StationTuneTest, AnIndexBeyondTheListIsNotFound)
{
    expectUntouched(post(kBeyond), HttpStatus::NotFound, "not_found");
}

// uses-cert: stamp GOLD BAA6-DB36-F65A-A29F
TEST_F(StationTuneTest, BadBodiesNeverReachTheTuner)
{
    for (const std::string_view body : {"nonsense", "{}"}) {
        expectUntouched(post(body), HttpStatus::BadRequest, "missing_field");
    }
}

// uses-cert: stamp GOLD 4CE9-1C58-4047-192D
TEST_F(StationTuneTest, AListNotLoadedYetIsUnavailable)
{
    store.saved = svc::StationListCondition::NotLoaded;

    expectUntouched(post(kFirst), HttpStatus::ServiceUnavailable,
                    "unavailable");
    EXPECT_EQ(store.calls.reads, 0U);
}

// uses-cert: stamp GOLD BD3E-9DD5-3CD2-719B
TEST_F(StationTuneTest, AnUnreadableListIsSaidSo)
{
    store.saved = svc::StationListCondition::Unreadable;

    expectUntouched(post(kFirst), HttpStatus::ServiceUnavailable,
                    "stations_unreadable");
    EXPECT_EQ(store.calls.reads, 0U);
}

// uses-cert: stamp GOLD F4DB-8C50-6CAF-A3E8
TEST_F(StationTuneTest, ADeniedCommandReachesNothing)
{
    gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(post(kFirst));
    expectNoRecall();
    EXPECT_EQ(store.calls.reads, 0U);
}

// uses-cert: stamp GOLD 3D90-E5AA-B1B6-7F3C
TEST_F(StationTuneTest, OtherMethodsAreNotServed)
{
    api_test::expectNotServed(endpoint, HttpMethod::Get);

    expectNoRecall();
    EXPECT_EQ(store.calls.reads, 0U);
}

/// With the analog side off, a recall powers it on and keeps the station.
// uses-cert: stamp GOLD 3240-794A-8868-6170
TEST_F(StationTuneTest, ARecallWithTheAnalogOffAnswersStarting)
{
    listen.start.answer = api::ListenStart::Starting;

    const auto response = post(kSecond);

    EXPECT_EQ(response.status, HttpStatus::Accepted);
    EXPECT_EQ(response.body, R"({"status":"starting"})");
    EXPECT_EQ(listen.start.calls.target,
              api_test::bbcStation().tuneTarget());
    EXPECT_EQ(listen.start.calls.channel, commands::Channel::Http);
    expectNoRecall();
}

/// A refused power-on answers as POST /api/analog/on and recalls nothing.
// uses-cert: stamp GOLD 659D-6D1C-2EA4-FE3E
TEST_F(StationTuneTest, ARefusedStartRecallsNothing)
{
    listen.start.answer =
        std::unexpected(platform::PlatformError::OtaInProgress);

    expectUntouched(post(kFirst), HttpStatus::Conflict, "ota_in_progress");
    EXPECT_EQ(listen.start.calls.listens, 0U);
}

/// A recall with the analog side on is listened once it succeeds.
// uses-cert: stamp GOLD 9213-6095-0525-6E2D
TEST_F(StationTuneTest, ARecallThatRanIsListened)
{
    EXPECT_EQ(post(kFirst).status, HttpStatus::Ok);

    EXPECT_EQ(listen.start.calls.listens, 1U);
    EXPECT_EQ(listen.start.calls.channel, commands::Channel::Http);
}

/// A recall that failed is not listened.
// uses-cert: stamp GOLD 3651-0F2F-C216-D2D5
TEST_F(StationTuneTest, AFailedRecallIsNotListened)
{
    tuner.failure = PortFailure::Rejected;

    static_cast<void>(post(kFirst));

    EXPECT_EQ(listen.start.calls.listens, 0U);
}

/// A station past the end never asks for the analog side.
// uses-cert: stamp GOLD 7989-AD6F-1FD5-F4F3
TEST_F(StationTuneTest, AMissingStationDoesNotStart)
{
    static_cast<void>(post(kBeyond));

    EXPECT_EQ(listen.start.calls.starts, 0U);
}

}  // namespace
