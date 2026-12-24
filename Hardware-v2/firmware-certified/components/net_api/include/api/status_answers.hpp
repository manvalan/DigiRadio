// uses-cert: stamp-file GOLD 3309-477E-5416-0AF6
/// @file
/// The short bodies that only say how a request went.
#pragma once

#include <string>
#include <string_view>

namespace api {

/// The body {"status":token}; see api::tokens.
[[nodiscard]] std::string statusAnswer(std::string_view token);

/// The body {"status":"error","reason":reason}. The reason is a short
/// token, never a secret.
[[nodiscard]] std::string errorAnswer(std::string_view reason);

/// The body {"error":token}, the error body of the legacy firmware. The
/// token is a short word, never a secret.
[[nodiscard]] std::string legacyErrorAnswer(std::string_view token);

}  // namespace api
