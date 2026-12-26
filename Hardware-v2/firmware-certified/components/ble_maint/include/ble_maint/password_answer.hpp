// uses-cert: stamp-file GOLD D56C-BE09-12D4-7281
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
    /// The flash is being written: nothing is stored now.
    Busy,
};

/// The answer with its status and its code as a JSON object.
[[nodiscard]] boot::HttpResponse answerResponse(PasswordAnswer answer);

/// The answer of a client that must wait, with the milliseconds to wait.
[[nodiscard]] boot::HttpResponse waitResponse(core::Delay<core::ms> wait);

}  // namespace ble_maint
