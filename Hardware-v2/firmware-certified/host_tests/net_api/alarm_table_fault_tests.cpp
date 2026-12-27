// uses-cert: stamp-file GOLD 6CA9-77A0-41E8-2FA8
/// @file
/// The one translation table of the refusals of /api/alarms: one test per
/// row, on the status and on the JSON (note N3 of F).

#include <gtest/gtest.h>

#include "api/alarm_table_fault.hpp"

using boot::HttpStatus;

namespace {

/// One row of the translation table and what the app reads of it.
// uses-cert: stamp GOLD D1AC-2A47-127E-3BE7
struct FaultAnswer {
    api::AlarmTableFault fault;
    HttpStatus status;
    const char* body;
};

/// The table of alarm_table_fault.hpp, written out again.
constexpr char kInvalid[] = R"({"error":"invalid_alarms"})";

// uses-cert: stamp GOLD 91B6-2DB9-F537-4814
class AlarmTableTranslation : public ::testing::TestWithParam<FaultAnswer> {
};

}  // namespace

// uses-cert: stamp GOLD C16E-6B6E-8CDD-06C8
TEST_P(AlarmTableTranslation, EachFaultHasItsAnswer)
{
    const auto response = api::alarmFaultResponse(GetParam().fault);

    EXPECT_EQ(response.status, GetParam().status);
    EXPECT_EQ(response.body, GetParam().body);
}

INSTANTIATE_TEST_SUITE_P(
    EachRow, AlarmTableTranslation,
    ::testing::Values(
        FaultAnswer{svc::AlarmError::BadHour, HttpStatus::BadRequest,
                    kInvalid},
        FaultAnswer{svc::AlarmError::BadMinute, HttpStatus::BadRequest,
                    kInvalid},
        FaultAnswer{svc::AlarmError::BadDays, HttpStatus::BadRequest,
                    kInvalid},
        FaultAnswer{svc::AlarmError::BadStation, HttpStatus::BadRequest,
                    kInvalid},
        FaultAnswer{svc::AlarmError::BadVolume, HttpStatus::BadRequest,
                    kInvalid},
        FaultAnswer{svc::AlarmError::BadDuration, HttpStatus::BadRequest,
                    kInvalid},
        FaultAnswer{svc::AlarmError::BadFadeIn, HttpStatus::BadRequest,
                    kInvalid},
        FaultAnswer{svc::AlarmTableError::BadPreset, HttpStatus::BadRequest,
                    kInvalid},
        FaultAnswer{svc::AlarmTableError::StationGone,
                    HttpStatus::BadRequest, kInvalid},
        FaultAnswer{svc::AlarmTableError::WebNotAvailable,
                    HttpStatus::BadRequest, kInvalid},
        FaultAnswer{svc::AlarmTableError::TooMany, HttpStatus::BadRequest,
                    kInvalid},
        FaultAnswer{svc::AlarmTableError::ListNotLoaded,
                    HttpStatus::ServiceUnavailable,
                    R"({"error":"stations_not_loaded"})"},
        FaultAnswer{api::AlarmRequestFault::EmptyBody,
                    HttpStatus::BadRequest, R"({"error":"empty_body"})"},
        FaultAnswer{api::AlarmRequestFault::Unreadable,
                    HttpStatus::BadRequest, kInvalid},
        FaultAnswer{api::AlarmRequestFault::Changed, HttpStatus::Conflict,
                    R"({"error":"alarms_changed"})"},
        FaultAnswer{api::AlarmRequestFault::PersistFailed,
                    HttpStatus::ServiceUnavailable,
                    R"({"error":"persist_failed"})"}));
