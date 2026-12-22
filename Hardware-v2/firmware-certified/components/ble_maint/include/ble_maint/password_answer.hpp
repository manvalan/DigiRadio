// uses-cert: stamp-file GOLD 37D8-D131-4A55-0045
/// @file
/// Answers of the password endpoint: one status and one code each, with no
/// text of the request in them.
#pragma once

#include <cstdint>

#include "boot/http_types.hpp"
#include "core/quantity.hpp"

namespace ble_maint {

/// What the endpoint answers. Each one has one HTTP status and one code.
enum class PasswordAnswer {
    Stored,
    BadRequest,
    PasswordMissing,
    PasswordInvalid,
    CurrentInvalid,
    AlreadySet,
    WrongCurrent,
    StoreReadFailed,
    RecordFailed,
    StoreWriteFailed,
    RecordCorrupt,
    RecordNewer,
};

/// The answer with its status and its code as a JSON object.
[[nodiscard]] boot::HttpResponse answerResponse(PasswordAnswer answer);

/// The answer of a client that must wait, with the milliseconds to wait.
[[nodiscard]] boot::HttpResponse waitResponse(core::Delay<core::ms> wait);

}  // namespace ble_maint
