// uses-cert: stamp-file GOLD 3D1E-3B34-C2C4-C791
/// @file
/// Answers of the password endpoint: one status and one code each, with no
/// text of the request in them.
#pragma once

#include <cstdint>

#include "boot/http_types.hpp"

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
[[nodiscard]] boot::HttpResponse waitResponse(std::uint64_t waitMs);

}  // namespace ble_maint
