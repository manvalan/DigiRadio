// uses-cert: stamp-file GOLD 7B66-1A12-315F-614F
/// @file
/// Values of the timer routes.
#pragma once

#include <cstddef>

namespace api {

/// printf form of a local minute, as the legacy firmware wrote it.
constexpr char kLocalMinuteForm[] = "%04d-%02u-%02uT%02d:%02d";

/// Room for any value of the fields of that form.
constexpr std::size_t kLocalMinuteRoom = 64;

}  // namespace api
