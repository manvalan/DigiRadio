// uses-cert: stamp-file GOLD F5C1-CB90-FB25-4B1D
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

}  // namespace api
