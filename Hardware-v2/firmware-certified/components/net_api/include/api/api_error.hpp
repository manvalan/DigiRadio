// uses-cert: stamp-file GOLD 0869-162F-9015-CC42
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
    TooLarge,
    /// A name that is there but empty.
    InvalidName
};

}  // namespace api
