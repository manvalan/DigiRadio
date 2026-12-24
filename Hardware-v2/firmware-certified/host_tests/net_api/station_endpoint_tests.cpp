// uses-cert: stamp-file GOLD 2BE5-1DCC-32BF-25C9
/// @file
/// The endpoints of the saved stations over a fake store.

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "api/station_codec.hpp"
#include "api/station_endpoints.hpp"
#include "endpoint_test_support.hpp"
#include "fake_station_store.hpp"
#include "station_test_values.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;
using svc::StationListError;

constexpr std::string_view kStationBody =
    R"({"name":"X","band":"fm","fm_frequency_khz":101500})";
constexpr std::string_view kEmptyNameBody =
    R"({"name":"","band":"fm","fm_frequency_khz":101500})";
constexpr std::string_view kNamelessBody =
    R"({"band":"fm","fm_frequency_khz":101500})";
constexpr std::string_view kIndexBody = R"({"index":2})";
constexpr std::string_view kMoveBody = R"({"from":1,"to":0})";
/// Positions no list of 20 stations can have.
constexpr std::string_view kBeyondIndexBody = R"({"index":20})";
constexpr std::string_view kBeyondMoveBody = R"({"from":0,"to":25})";

/// One store error with its reason and the status of each change.
// uses-cert: stamp GOLD 80E8-AC8B-140A-9FAC
struct ErrorRow {
    StationListError error;
    std::string_view reason;
    HttpStatus changed;
    HttpStatus moved;
};

constexpr auto kErrorRows = std::to_array<ErrorRow>({
    {StationListError::Full, "full", HttpStatus::Conflict,
     HttpStatus::Conflict},
    {StationListError::Duplicate, "duplicate", HttpStatus::Conflict,
     HttpStatus::Conflict},
    {StationListError::SlotInUse, "slot_in_use", HttpStatus::Conflict,
     HttpStatus::Conflict},
    {StationListError::NotFound, "not_found", HttpStatus::NotFound,
     HttpStatus::Conflict},
    {StationListError::PersistFailed, "persist_failed", HttpStatus::Conflict,
     HttpStatus::Conflict},
    {StationListError::NotConfirmed, "not_confirmed", HttpStatus::BadRequest,
     HttpStatus::BadRequest},
    {StationListError::NotUnreadable, "not_unreadable", HttpStatus::Conflict,
     HttpStatus::Conflict},
});

/// The answer that reports a reason.
// uses-cert: stamp GOLD 4FAF-CDF4-B8D6-9077
std::string errorBody(std::string_view reason)
{
    return R"({"status":"error","reason":")" + std::string(reason) + R"("})";
}

/// An FM add body as the app sends it.
// uses-cert: stamp GOLD 3284-6E7E-ED76-F1D9
std::string fmBody(std::uint32_t khz)
{
    return R"({"name":"X","band":"fm","fm_frequency_khz":)" +
           std::to_string(khz) + "}";
}

/// The fakes and the three endpoints over them.
// uses-cert: stamp GOLD 27FF-29AD-E965-6171
class StationEndpointTest : public ::testing::Test {
protected:
    api_test::FakeStationStore store;
    api_test::FakeCommandGate gate;
    api::StationsEndpoint stations{store, gate};
    api::StationRemoveEndpoint removal{store, gate};
    api::StationReorderEndpoint reorder{store, gate};

    /// The answer of an endpoint to a POST.
    // uses-cert: stamp GOLD F2F9-6B48-0560-DFF5
    static boot::HttpResponse post(boot::IEndpoint &endpoint,
                                   std::string_view body)
    {
        const std::string text(body);
        return endpoint.handle(requestOf(HttpMethod::Post, text));
    }

    /// 503 with a reason, with no other call of the store.
    // uses-cert: stamp GOLD 251C-87A5-B080-2002
    void expectStopped(const boot::HttpResponse &response,
                       std::string_view reason) const
    {
        EXPECT_EQ(response.status, HttpStatus::ServiceUnavailable);
        EXPECT_EQ(response.body, errorBody(reason));
        EXPECT_EQ(store.calls.reads, 0U);
        EXPECT_EQ(store.calls.mutations, 0U);
    }

    /// The four requests answer 503 with a reason.
    // uses-cert: stamp GOLD 6D7D-B501-40DC-3291
    void expectAllStopped(std::string_view reason)
    {
        expectStopped(stations.handle(requestOf(HttpMethod::Get)), reason);
        expectStopped(post(stations, kStationBody), reason);
        expectStopped(post(removal, kIndexBody), reason);
        expectStopped(post(reorder, kMoveBody), reason);
    }

    /// The three changes answer the row of an error.
    // uses-cert: stamp GOLD 8936-09FA-B38F-5DA0
    void expectRow(const ErrorRow &row)
    {
        const auto added = post(stations, kStationBody);
        const auto removed = post(removal, kIndexBody);
        const auto moved = post(reorder, kMoveBody);

        EXPECT_EQ(added.status, row.changed) << row.reason;
        EXPECT_EQ(removed.status, row.changed) << row.reason;
        EXPECT_EQ(moved.status, row.moved) << row.reason;
        EXPECT_EQ(added.body, errorBody(row.reason));
        EXPECT_EQ(removed.body, errorBody(row.reason));
        EXPECT_EQ(moved.body, errorBody(row.reason));
    }
};

// uses-cert: stamp GOLD 8B1E-C580-5961-712F
TEST_F(StationEndpointTest, GetListsTheStationsAndChangesNothing)
{
    store.stations = {api_test::jazzStation()};

    const auto response = stations.handle(requestOf(HttpMethod::Get));

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, api::serializeStations(store.stations));
    EXPECT_EQ(gate.asked, commands::CommandId::StationsRead);
    EXPECT_EQ(store.calls.reads, 1U);
    EXPECT_EQ(store.calls.mutations, 0U);
}

// uses-cert: stamp GOLD F0D9-9B96-FF6E-8F72
TEST_F(StationEndpointTest, PostSavesTheStation)
{
    const auto response = post(stations, kStationBody);

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, R"({"status":"saved"})");
    EXPECT_EQ(gate.asked, commands::CommandId::StationsWrite);
    ASSERT_EQ(store.stations.size(), 1U);
    EXPECT_EQ(store.stations.front().name(), "X");
}

// uses-cert: stamp GOLD 6760-145E-30AC-FCFA
TEST_F(StationEndpointTest, RemoveNamesThePosition)
{
    const auto response = post(removal, kIndexBody);

    EXPECT_EQ(response.body, R"({"status":"removed"})");
    EXPECT_EQ(gate.asked, commands::CommandId::StationsWrite);
    EXPECT_EQ(store.calls.position, 2U);
    EXPECT_EQ(store.calls.mutations, 1U);
}

// uses-cert: stamp GOLD E915-27D1-8384-4220
TEST_F(StationEndpointTest, ReorderNamesBothPositions)
{
    const auto response = post(reorder, kMoveBody);

    EXPECT_EQ(response.body, R"({"status":"reordered"})");
    EXPECT_EQ(gate.asked, commands::CommandId::StationsWrite);
    EXPECT_EQ(store.calls.position, 1U);
    EXPECT_EQ(store.calls.destination, 0U);
}

// uses-cert: stamp GOLD 3F04-2861-7930-4F6F
TEST_F(StationEndpointTest, APositionBeyondEveryListIsNotFound)
{
    const auto removed = post(removal, kBeyondIndexBody);
    const auto moved = post(reorder, kBeyondMoveBody);

    EXPECT_EQ(removed.status, HttpStatus::NotFound);
    EXPECT_EQ(removed.body, errorBody("not_found"));
    EXPECT_EQ(moved.status, HttpStatus::Conflict);
    EXPECT_EQ(moved.body, errorBody("not_found"));
    EXPECT_EQ(store.calls.mutations, 0U);
}

// uses-cert: stamp GOLD D3DF-C8FE-0D64-39ED
TEST_F(StationEndpointTest, EveryStoreErrorHasItsRow)
{
    for (const ErrorRow &row : kErrorRows) {
        store.failure = row.error;
        expectRow(row);
    }
}

// uses-cert: stamp GOLD 1E94-70C0-A66A-9047
TEST_F(StationEndpointTest, BadBodiesNeverReachTheStore)
{
    for (boot::IEndpoint *endpoint :
         std::to_array<boot::IEndpoint *>({&stations, &removal, &reorder})) {
        for (const std::string_view body : {"nonsense", "{}"}) {
            const auto response = post(*endpoint, body);

            EXPECT_EQ(response.status, HttpStatus::BadRequest);
            EXPECT_EQ(response.body, errorBody("missing_field"));
        }
    }
    EXPECT_EQ(store.calls.mutations, 0U);
}

// uses-cert: stamp GOLD AE31-CB28-C9A3-551A
TEST_F(StationEndpointTest, AnEmptyNameIsInvalidName)
{
    const auto response = post(stations, kEmptyNameBody);

    EXPECT_EQ(response.status, HttpStatus::BadRequest);
    EXPECT_EQ(response.body, errorBody("invalid_name"));
    EXPECT_EQ(store.calls.mutations, 0U);
}

/// As in the legacy firmware, a name that is not there is a missing field.
// uses-cert: stamp GOLD 21B1-4152-F9F4-5EBF
TEST_F(StationEndpointTest, AMissingNameIsAMissingField)
{
    const auto response = post(stations, kNamelessBody);

    EXPECT_EQ(response.status, HttpStatus::BadRequest);
    EXPECT_EQ(response.body, errorBody("missing_field"));
    EXPECT_EQ(store.calls.mutations, 0U);
}

// uses-cert: stamp GOLD 27F0-D6C9-9E47-CAA0
TEST_F(StationEndpointTest, OtherMethodsAreNotServed)
{
    api_test::expectNotServed(stations, HttpMethod::Put);
    api_test::expectNotServed(removal, HttpMethod::Get);
    api_test::expectNotServed(reorder, HttpMethod::Get);

    EXPECT_EQ(store.calls.reads, 0U);
    EXPECT_EQ(store.calls.mutations, 0U);
}

// uses-cert: stamp GOLD E068-A362-BE7A-96C1
TEST_F(StationEndpointTest, DeniedCommandsDoNotReachTheStore)
{
    gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(stations.handle(requestOf(HttpMethod::Get)));
    api_test::expectForbidden(post(stations, kStationBody));
    api_test::expectForbidden(post(removal, kIndexBody));
    api_test::expectForbidden(post(reorder, kMoveBody));
    EXPECT_EQ(store.calls.reads, 0U);
    EXPECT_EQ(store.calls.mutations, 0U);
}

// uses-cert: stamp GOLD B58A-C781-6F41-A1D3
TEST_F(StationEndpointTest, EveryRequestIsUnavailableUntilLoaded)
{
    store.saved = svc::StationListCondition::NotLoaded;

    expectAllStopped("unavailable");
}

// uses-cert: stamp GOLD 4A7D-71AC-9B17-71E2
TEST_F(StationEndpointTest, EveryRequestSaysTheSavedListIsUnreadable)
{
    store.saved = svc::StationListCondition::Unreadable;

    expectAllStopped("stations_unreadable");
}

// uses-cert: stamp GOLD D524-88FC-1F98-8B3B
TEST_F(StationEndpointTest, AddAcceptsTheEndsAndTheStepsOfTheFmBand)
{
    for (const std::uint32_t khz : api_test::kFmAccepted) {
        const auto response = post(stations, fmBody(khz));

        EXPECT_EQ(response.status, HttpStatus::Ok) << khz;
        ASSERT_FALSE(store.stations.empty()) << khz;
        EXPECT_EQ(store.stations.back().fmFrequency(),
                  core::Frequency<core::kHz>{khz});
    }
}

// uses-cert: stamp GOLD F587-F085-4C73-C75F
TEST_F(StationEndpointTest, AddRefusesOutsideTheFmBandAndOffItsStep)
{
    for (const std::uint32_t khz : api_test::kFmRefused) {
        const auto response = post(stations, fmBody(khz));

        EXPECT_EQ(response.status, HttpStatus::BadRequest) << khz;
        EXPECT_EQ(response.body, errorBody("missing_field")) << khz;
    }
    EXPECT_EQ(store.calls.mutations, 0U);
}

}  // namespace
