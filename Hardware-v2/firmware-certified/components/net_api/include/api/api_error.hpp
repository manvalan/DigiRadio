// uses-cert: stamp-file GOLD C0C4-E70E-928C-0680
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
