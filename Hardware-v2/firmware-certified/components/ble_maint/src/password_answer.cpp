// uses-cert: stamp-file GOLD 3A78-65FD-6310-A513
/// @file
/// Status and code of each answer of the password endpoint.

#include "ble_maint/password_answer.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <limits>
#include <string_view>

#include "ble_maint/password_endpoint_constants.hpp"
#include "ble_maint/router_constants.hpp"
#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace ble_maint {

namespace {

/// Status and code of one answer.
// uses-cert: stamp GOLD 9E0F-44FF-8E81-4B1D
struct AnswerText {
    boot::HttpStatus status;
    std::string_view code;
};

/// Texts of the answers, in the order of PasswordAnswer.
constexpr auto kAnswerTexts = std::to_array<AnswerText>({
    {boot::HttpStatus::Ok, kStatusStored},
    {boot::HttpStatus::BadRequest, kErrorBadRequest},
    {boot::HttpStatus::BadRequest, kErrorPasswordMissing},
    {boot::HttpStatus::BadRequest, kErrorPasswordInvalid},
    {boot::HttpStatus::BadRequest, kErrorCurrentInvalid},
    {boot::HttpStatus::Conflict, kErrorAlreadySet},
    {boot::HttpStatus::Forbidden, kErrorWrongCurrent},
    {boot::HttpStatus::InternalError, kErrorStoreRead},
    {boot::HttpStatus::InternalError, kErrorRecordFailed},
    {boot::HttpStatus::InternalError, kErrorStoreWrite},
    {boot::HttpStatus::Conflict, kErrorRecordCorrupt},
    {boot::HttpStatus::Conflict, kErrorRecordNewer},
    {boot::HttpStatus::Conflict, kErrorBusy},
});

static_assert(kAnswerTexts.size() ==
                  static_cast<std::size_t>(PasswordAnswer::Busy) + 1,
              "one text for each answer");

}  // namespace

// uses-cert: stamp GOLD F430-6966-068C-D548
boot::HttpResponse answerResponse(PasswordAnswer answer)
{
    const AnswerText& text = kAnswerTexts[static_cast<std::size_t>(answer)];
    boot::JsonObjectBuilder json;
    const bool stored = answer == PasswordAnswer::Stored;
    json.addText(stored ? boot::kJsonStatusField : boot::kJsonErrorField,
                 text.code);
    return boot::HttpResponse{text.status, json.str()};
}

// uses-cert: stamp GOLD 1DC0-740A-0EC3-1637
boot::HttpResponse waitResponse(core::Delay<core::ms> wait)
{
    constexpr std::int64_t kLargest =
        std::numeric_limits<std::uint32_t>::max();
    boot::JsonObjectBuilder json;
    json.addText(boot::kJsonErrorField, kErrorWaiting);
    json.addNumber(kRetryAfterField,
                   static_cast<std::uint32_t>(
                       std::min(wait.value(), kLargest)));
    return boot::HttpResponse{boot::HttpStatus::TooManyRequests, json.str()};
}

}  // namespace ble_maint
