// uses-cert: stamp-file GOLD F257-64C0-B773-83F2
/// @file
/// The status and the reason of each failure of a job route.

#include "api/job_failure.hpp"

#include <array>
#include <cstddef>
#include <string_view>

#include "api/curve_keys.hpp"
#include "api/json_keys.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

using boot::HttpStatus;

/// Status and reason of one failure.
// uses-cert: stamp GOLD 08B1-E9DA-3D35-8D93
struct JobRow {
    HttpStatus status;
    std::string_view reason;
};

/// The rows, in the order of JobFailure.
constexpr auto kJobRows = std::to_array<JobRow>({
    {HttpStatus::ServiceUnavailable, tokens::kUnavailable},
    {HttpStatus::Conflict, tokens::kAnalogOff},
    {HttpStatus::Conflict, tokens::kBusy},
    {HttpStatus::Conflict, tokens::kTimeout},
    {HttpStatus::Conflict, tokens::kRejected},
    {HttpStatus::BadRequest, tokens::kInvalidJson},
    {HttpStatus::BadRequest, tokens::kUnknownChannel},
    {HttpStatus::Conflict, tokens::kNotMeasured},
    {HttpStatus::InternalError, tokens::kStoreFailed},
});

static_assert(kJobRows.size() ==
                  static_cast<std::size_t>(JobFailure::StoreFailed) + 1,
              "every job failure needs its row");

}  // namespace

// uses-cert: stamp GOLD AC5E-5D91-ED54-B711
boot::HttpResponse jobFailureResponse(JobFailure failure)
{
    const JobRow& row = kJobRows.at(static_cast<std::size_t>(failure));
    return {row.status, errorAnswer(row.reason)};
}

}  // namespace api
