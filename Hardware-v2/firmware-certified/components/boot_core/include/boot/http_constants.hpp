// uses-cert: stamp-file GOLD 5F3A-C02C-130E-1B3B
/// @file
/// Port and paths of the HTTP endpoints used by the boot path.
#pragma once

#include <cstdint>

namespace boot {

/// TCP port of the device HTTP server.
constexpr std::uint16_t kHttpPort = 80;

/// Endpoint that reports the state of the device.
constexpr char kHealthPath[] = "/api/health";

/// Endpoint that receives a new firmware image. Same path as the safe image,
/// so one upload script serves both images.
constexpr char kOtaPath[] = "/api/system/ota";

/// Endpoint that asks the device to start the safe image.
constexpr char kRecoveryPath[] = "/api/recovery/safe";

/// Size in bytes of the blocks in which a firmware image is streamed.
constexpr std::size_t kOtaChunkBytes = 4096;

/// HTTP status code of a successful answer.
constexpr std::uint16_t kHttpStatusOk = 200;

/// HTTP status code of a request that is malformed or misses its length.
constexpr std::uint16_t kHttpStatusBadRequest = 400;

/// HTTP status code of a path that no endpoint serves.
constexpr std::uint16_t kHttpStatusNotFound = 404;

/// HTTP status code of a request that conflicts with the device state.
constexpr std::uint16_t kHttpStatusConflict = 409;

/// HTTP status code of a body larger than the slot it must fill.
constexpr std::uint16_t kHttpStatusPayloadTooLarge = 413;

/// HTTP status code of a failure inside the device.
constexpr std::uint16_t kHttpStatusInternalError = 500;

}  // namespace boot
