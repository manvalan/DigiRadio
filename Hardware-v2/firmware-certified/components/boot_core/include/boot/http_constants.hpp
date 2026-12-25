// uses-cert: stamp-file GOLD B925-E78D-A233-A139
/// @file
/// Port and paths of the HTTP endpoints used by the boot path.
#pragma once

#include <cstdint>

#include "core/id_ranges.hpp"
#include "core/quantity.hpp"

namespace boot {

/// TCP port of the device HTTP server.
constexpr core::TcpPort kHttpPort =
    core::TcpPort::fixed(core::Id<core::TcpPortTag>{80});

/// Endpoint that reports the state of the device.
constexpr char kHealthPath[] = "/api/health";

/// Endpoint that receives a new firmware image. Same path as the safe image,
/// so one upload script serves both images.
constexpr char kOtaPath[] = "/api/system/ota";

/// Endpoint that asks the device to start the safe image.
constexpr char kRecoveryPath[] = "/api/recovery/safe";

/// Endpoint that records the consent to confirm the running image. It
/// confirms nothing by itself.
constexpr char kConfirmConsentPath[] = "/api/system/confirm-consent";

/// Endpoint that reports the state of the Bluetooth module.
constexpr char kBtStatusPath[] = "/api/bt/status";

/// Endpoint that asks to open the Bluetooth pairing window.
constexpr char kBtPairPath[] = "/api/bt/pair";

/// Size in bytes of the blocks in which a firmware image is streamed.
constexpr std::size_t kOtaChunkBytes = 4096;

/// Seconds an accepted upload tells the client to wait, as the legacy
/// firmware. The restart itself follows kRestartDelay.
constexpr core::Delay<core::s> kOtaReportedRebootDelay{3};

/// HTTP status code of a successful answer.
constexpr std::uint16_t kHttpStatusOk = 200;

/// HTTP status code of a page the client already holds, unchanged.
constexpr std::uint16_t kHttpStatusNotModified = 304;

/// HTTP status code of a request taken in and not finished yet.
constexpr std::uint16_t kHttpStatusAccepted = 202;

/// HTTP status code of a request that is malformed or misses its length.
constexpr std::uint16_t kHttpStatusBadRequest = 400;

/// HTTP status code of a request whose credentials are known and wrong.
constexpr std::uint16_t kHttpStatusForbidden = 403;

/// HTTP status code of a client that must wait before it tries again.
constexpr std::uint16_t kHttpStatusTooManyRequests = 429;

/// HTTP status code of a path that no endpoint serves.
constexpr std::uint16_t kHttpStatusNotFound = 404;

/// HTTP status code of a request that conflicts with the device state.
constexpr std::uint16_t kHttpStatusConflict = 409;

/// HTTP status code of a body larger than the slot it must fill.
constexpr std::uint16_t kHttpStatusPayloadTooLarge = 413;

/// HTTP status code of a failure inside the device.
constexpr std::uint16_t kHttpStatusInternalError = 500;

/// HTTP status code of a part of the device that cannot serve now.
constexpr std::uint16_t kHttpStatusServiceUnavailable = 503;

/// HTTP status code of a request that is well formed and cannot be done
/// with what it asks.
constexpr std::uint16_t kHttpStatusUnprocessableContent = 422;

/// HTTP status code of a part of the device that answered with a failure.
constexpr std::uint16_t kHttpStatusBadGateway = 502;

}  // namespace boot
