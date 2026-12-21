// uses-cert: stamp-file GOLD 458F-AD18-FF35-5BE7
/// @file
/// Port and paths of the HTTP endpoints used by the boot path.
#pragma once

#include <cstdint>

namespace boot {

/// TCP port of the device HTTP server.
constexpr std::uint16_t kHttpPort = 80;

/// Endpoint that reports the state of the device.
constexpr char kHealthPath[] = "/api/health";

/// Endpoint that receives a new firmware image.
constexpr char kOtaPath[] = "/api/ota";

/// Endpoint that asks the device to start the safe image.
constexpr char kRecoveryPath[] = "/api/recovery/safe";

}  // namespace boot
