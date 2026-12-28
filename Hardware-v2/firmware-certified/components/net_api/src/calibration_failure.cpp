// uses-cert: stamp-file GOLD EB16-3372-19E5-6864
/// @file
/// The status and the reason of each calibration failure.

#include "api/calibration_failure.hpp"

#include <array>
#include <cstddef>
#include <string_view>

#include "api/json_keys.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

using boot::HttpStatus;

/// Status and reason of one failure.
// uses-cert: stamp GOLD 5B68-7548-E475-FE62
struct Row {
    HttpStatus status;
    std::string_view reason;
};

/// The rows, in the order of CalibrationFailure.
constexpr auto kRows = std::to_array<Row>({
    {HttpStatus::ServiceUnavailable, tokens::kUnavailable},
    // 409 as the job routes: the person switches the audio on.
    {HttpStatus::Conflict, tokens::kAnalogOff},
    {HttpStatus::Conflict, tokens::kBusy},
    {HttpStatus::Conflict, tokens::kTimeout},
    {HttpStatus::Conflict, tokens::kRejected},
    {HttpStatus::Conflict, tokens::kListening},
    {HttpStatus::UnprocessableContent, tokens::kWeakSignal},
    {HttpStatus::UnprocessableContent, tokens::kUnstable},
    {HttpStatus::UnprocessableContent, tokens::kStationsDisagree},
    {HttpStatus::UnprocessableContent, tokens::kOutOfLimits},
    {HttpStatus::InternalError, tokens::kBootFailed},
    {HttpStatus::BadGateway, tokens::kTuneFailed},
    {HttpStatus::Conflict, tokens::kNotMeasured},
});

static_assert(kRows.size() ==
                  static_cast<std::size_t>(CalibrationFailure::NotMeasured) +
                      1,
              "every calibration failure needs its row");

}  // namespace

// uses-cert: stamp GOLD 5C75-FEA7-F543-5752
boot::HttpResponse calibrationFailureResponse(CalibrationFailure failure)
{
    const Row& row = kRows.at(static_cast<std::size_t>(failure));
    return {row.status, errorAnswer(row.reason)};
}

}  // namespace api
