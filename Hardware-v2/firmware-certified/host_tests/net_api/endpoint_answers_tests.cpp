// uses-cert: stamp-file GOLD 84CC-4A34-F43C-0B2C
/// @file
/// Every row of the status and reason tables, and the command gate.

#include <array>

#include <gtest/gtest.h>

#include "api/command_gate.hpp"
#include "api/endpoint_answers.hpp"

namespace {

using api::ApiError;
using api::BodyRule;
using api::PortFailure;
using boot::HttpStatus;

/// What one failure must answer in both families.
// uses-cert: stamp GOLD BE1C-EF5B-0703-304F
struct ExpectedRow {
    PortFailure failure;
    HttpStatus tuner;
    HttpStatus audio;
    const char *body;
};

constexpr auto kRows = std::to_array<ExpectedRow>({
    {PortFailure::Unavailable, HttpStatus::ServiceUnavailable,
     HttpStatus::ServiceUnavailable,
     R"({"status":"error","reason":"unavailable"})"},
    {PortFailure::AnalogOff, HttpStatus::ServiceUnavailable,
     HttpStatus::ServiceUnavailable,
     R"({"status":"error","reason":"analog_off"})"},
    {PortFailure::NotBooted, HttpStatus::Conflict, HttpStatus::Conflict,
     R"({"status":"error","reason":"not_booted"})"},
    {PortFailure::Timeout, HttpStatus::Conflict, HttpStatus::InternalError,
     R"({"status":"error","reason":"timeout"})"},
    {PortFailure::Rejected, HttpStatus::Conflict, HttpStatus::Conflict,
     R"({"status":"error","reason":"rejected"})"},
    {PortFailure::NotFound, HttpStatus::NotFound, HttpStatus::NotFound,
     R"({"status":"error","reason":"not_found"})"},
    {PortFailure::StoreFailed, HttpStatus::InternalError,
     HttpStatus::InternalError,
     R"({"status":"error","reason":"store_failed"})"},
    {PortFailure::Busy, HttpStatus::Conflict, HttpStatus::Conflict,
     R"({"status":"error","reason":"busy"})"},
    {PortFailure::TuneFailed, HttpStatus::Conflict, HttpStatus::Conflict,
     R"({"status":"error","reason":"tune_failed"})"},
});

/// Each port failure has the status of its family and its reason.
// uses-cert: stamp GOLD D0F0-2337-E7CC-A142
TEST(EndpointAnswersTest, EveryPortFailureRow)
{
    for (const ExpectedRow &row : kRows) {
        const auto tuner =
            api::portFailureResponse(api::PortDomain::Tuner, row.failure);
        const auto audio =
            api::portFailureResponse(api::PortDomain::Audio, row.failure);

        EXPECT_EQ(tuner.status, row.tuner) << row.body;
        EXPECT_EQ(audio.status, row.audio) << row.body;
        EXPECT_EQ(tuner.body, row.body);
        EXPECT_EQ(audio.body, row.body);
    }
}

/// What one failure must answer to the status query.
// uses-cert: stamp GOLD B959-AE8B-9300-8261
struct StatusRow {
    PortFailure failure;
    HttpStatus status;
};

constexpr auto kStatusRows = std::to_array<StatusRow>({
    {PortFailure::Unavailable, HttpStatus::ServiceUnavailable},
    {PortFailure::AnalogOff, HttpStatus::ServiceUnavailable},
    {PortFailure::NotBooted, HttpStatus::InternalError},
    {PortFailure::Timeout, HttpStatus::InternalError},
    {PortFailure::Rejected, HttpStatus::InternalError},
    {PortFailure::NotFound, HttpStatus::InternalError},
    {PortFailure::StoreFailed, HttpStatus::InternalError},
    {PortFailure::Busy, HttpStatus::InternalError},
    {PortFailure::TuneFailed, HttpStatus::InternalError},
});

/// The status query answers as the legacy firmware: 500 with the reason,
/// 503 only for a missing tuner or analog supply.
// uses-cert: stamp GOLD F40B-2C72-4070-7B83
TEST(EndpointAnswersTest, EveryStatusQueryRow)
{
    for (const StatusRow &row : kStatusRows) {
        const auto answer = api::portFailureResponse(
            api::PortDomain::TunerStatus, row.failure);
        const auto command =
            api::portFailureResponse(api::PortDomain::Tuner, row.failure);

        EXPECT_EQ(answer.status, row.status) << command.body;
        EXPECT_EQ(answer.body, command.body);
    }
}

/// Tune and play name every refusal invalid_json, as the legacy firmware.
// uses-cert: stamp GOLD 25BF-0156-F094-7C07
TEST(EndpointAnswersTest, TuneAndPlayAlwaysSayInvalidJson)
{
    for (const ApiError error :
         {ApiError::InvalidJson, ApiError::MissingField, ApiError::WrongType,
          ApiError::OutOfRange, ApiError::TooLarge}) {
        EXPECT_EQ(
            api::requestErrorToken(BodyRule::AlwaysInvalidJson, error),
            "invalid_json");
    }
}

/// Seek and audio tell an unreadable body from a bad member.
// uses-cert: stamp GOLD 23E2-75F3-37D8-9768
TEST(EndpointAnswersTest, SeekAndAudioNameByMember)
{
    const BodyRule rule = BodyRule::ByMember;

    EXPECT_EQ(api::requestErrorToken(rule, ApiError::InvalidJson),
              "invalid_json");
    EXPECT_EQ(api::requestErrorToken(rule, ApiError::TooLarge),
              "invalid_json");
    EXPECT_EQ(api::requestErrorToken(rule, ApiError::MissingField),
              "missing_field");
    EXPECT_EQ(api::requestErrorToken(rule, ApiError::WrongType),
              "missing_field");
    EXPECT_EQ(api::requestErrorToken(rule, ApiError::OutOfRange),
              "missing_field");
}

/// Refused bodies are a 400, a refused command a 403.
// uses-cert: stamp GOLD 58C3-8496-CC3B-627A
TEST(EndpointAnswersTest, RefusalStatuses)
{
    const auto body = api::requestErrorResponse(BodyRule::ByMember,
                                                ApiError::MissingField);
    const auto command = api::forbiddenResponse();

    EXPECT_EQ(body.status, HttpStatus::BadRequest);
    EXPECT_EQ(body.body, R"({"status":"error","reason":"missing_field"})");
    EXPECT_EQ(command.status, HttpStatus::Forbidden);
    EXPECT_EQ(command.body, R"({"status":"error","reason":"forbidden"})");
}

/// The product gate admits the radio and audio commands over HTTP.
// uses-cert: stamp GOLD 0F88-A18D-8B01-960B
TEST(CommandGateTest, HttpGateAdmitsRadioAndAudio)
{
    const api::HttpCommandGate gate;

    for (const commands::CommandId id :
         {commands::CommandId::RadioRead, commands::CommandId::RadioControl,
          commands::CommandId::AudioRead, commands::CommandId::AudioWrite}) {
        EXPECT_EQ(gate.verdict(id), commands::Verdict::Allowed);
    }
}

}  // namespace
