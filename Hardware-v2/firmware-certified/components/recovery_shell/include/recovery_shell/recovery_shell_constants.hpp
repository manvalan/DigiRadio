// uses-cert: stamp-file GOLD 53BB-8D8D-95B5-6A3D
/// @file
/// Every value of the board side of the recovery installer.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace recovery_shell {

/// Bytes of the slot read at once while its digest is computed.
constexpr std::size_t kDigestBlockBytes = 4096;

/// Longest one call of the image download may wait.
constexpr core::Delay<core::ms> kImageCallWait{10000};

/// Longest a whole image download may take.
constexpr core::Delay<core::ms> kImageDownloadDeadline{3 * 60 * 1000};

/// Bytes of the image asked in one read.
constexpr std::size_t kImageReadChunkBytes = 4096;

}  // namespace recovery_shell

namespace recovery_shell {

/// NVS key of the record of the installation.
constexpr char kInstallRecordKey[] = "record";

/// Layout of the stored record: version, digest, tries, stage.
constexpr std::uint8_t kInstallRecordVersion = 1;
constexpr std::size_t kRecordDigestAt = 1;
constexpr std::size_t kRecordAttemptsAt = 33;
constexpr std::size_t kRecordStageAt = 34;
constexpr std::size_t kRecordBytes = 35;

}  // namespace recovery_shell
