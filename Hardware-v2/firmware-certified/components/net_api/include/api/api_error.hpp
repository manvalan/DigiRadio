// uses-cert: stamp-file GOLD 414E-E141-8994-D239
/// @file
/// Why a request of the app cannot be served.
#pragma once

namespace api {

/// Failures of reading a request body.
enum class ApiError {
    InvalidJson,
    MissingField,
    WrongType,
    OutOfRange,
    TooLarge
};

}  // namespace api
