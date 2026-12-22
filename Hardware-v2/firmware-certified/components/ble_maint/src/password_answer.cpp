// uses-cert: stamp-file GOLD 606D-3888-859E-37C6
/// @file
/// Status and code of each answer of the password endpoint.

#include "ble_maint/password_answer.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <limits>
#include <string_view>

#include "ble_maint/password_endpoint_constants.hpp"
#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace ble_maint {

namespace {

/// Status and code of one answer.
// uses-cert: stamp GOLD 1041-F434-7C0F-129E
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
});

}  // namespace

// uses-cert: stamp GOLD 17D7-820E-6577-FB35
boot::HttpResponse answerResponse(PasswordAnswer answer)
{
    const AnswerText& text = kAnswerTexts[static_cast<std::size_t>(answer)];
    boot::JsonObjectBuilder json;
    const bool stored = answer == PasswordAnswer::Stored;
    json.addText(stored ? boot::kJsonStatusField : boot::kJsonErrorField,
                 text.code);
    return boot::HttpResponse{text.status, json.str()};
}

// uses-cert: stamp GOLD F210-3D7D-FAC8-1122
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
