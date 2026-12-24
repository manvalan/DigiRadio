// uses-cert: stamp-file GOLD D4FF-EBCB-C01F-22A3
/// @file
/// Why the recovery image is not installed.
#pragma once

#include <cstdint>

namespace recovery {

/// The first rule that stops an installation.
enum class InstallRefusal : std::uint8_t {
    /// The address is not a file of the release folder of the site.
    BadUrl,
    /// The version is not vX.Y.Z[-suffix].
    BadVersion,
    /// The text is not 64 lowercase hexadecimal digits.
    BadDigest,
    /// The image is empty, or not as long as the entry says.
    BadSize,
    /// The image is larger than a slot.
    TooBig,
    /// The appended digest of the image is not in the approved list.
    NotListed,
    /// The running image is on trial or the listening hour is open.
    NotConfirmed,
    /// The analog section is on.
    AudioOn,
    /// An update or an upload is running.
    OtaBusy,
    /// The battery is low and nothing feeds the board.
    PowerLow,
    /// The network is down.
    NoNetwork,
    /// The radio is passing to the safe image.
    SafeSwitchInProgress,
    /// This image was installed already.
    AlreadyInstalled,
    /// Every try allowed for this digest has failed.
    AttemptsExhausted,
    /// The other slot holds a production image.
    TargetProduction,
    /// The slot to write is running, or the slots cannot be read.
    TargetRunning,
    /// The last download failed too recently to try again.
    RetryLater,
    /// The image could not be downloaded.
    Download,
    /// The bytes do not have the digest of the entry, or the digest appended
    /// to them.
    Digest,
    /// The bytes are not an application image.
    NotApp,
    /// The image has no digest appended where its layout puts it.
    NoImageDigest,
    /// The image lacks the marker of a recovery image.
    NotSafe,
    /// The flash could not be erased, written or read.
    Flash,
    /// The record of the installation could not be saved.
    Record,
    /// The old image of the slot could not be kept, so nothing is erased.
    Backup,
    /// The installation took longer than it may.
    Deadline
};

}  // namespace recovery
