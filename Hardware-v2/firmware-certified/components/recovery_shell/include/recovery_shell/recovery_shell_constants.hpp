// uses-cert: stamp-file GOLD 2D23-C385-F91D-41EF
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

/// Rest between two blocks of the flash, so the other tasks run.
constexpr core::Delay<core::ms> kRecoveryBlockPause{10};

/// Time between two reads of the manifest for the installer.
constexpr core::Delay<core::ms> kRecoveryInterval{10 * 60 * 1000};

/// How often the services loop looks whether that read is due.
constexpr core::Delay<core::ms> kRecoveryPollPeriod{30 * 1000};

}  // namespace recovery_shell

namespace recovery_shell {

/// NVS key of the record of the installation.
constexpr char kInstallRecordKey[] = "record";

/// Layout of the stored record: version, digest, tries, stage, then the old
/// image of the slot, its length (zero when there is none) and its digest.
constexpr std::uint8_t kInstallRecordVersion = 2;
constexpr std::size_t kRecordDigestAt = 1;
constexpr std::size_t kRecordAttemptsAt = 33;
constexpr std::size_t kRecordStageAt = 34;
constexpr std::size_t kRecordOldSizeAt = 35;
constexpr std::size_t kRecordOldDigestAt = 39;
constexpr std::size_t kRecordBytes = 71;

}  // namespace recovery_shell
