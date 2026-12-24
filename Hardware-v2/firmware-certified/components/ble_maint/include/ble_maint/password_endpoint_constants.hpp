// uses-cert: stamp-file GOLD 6BCC-38F3-ECEB-32A7
/// @file
/// Path, error codes and texts of the password endpoint.
#pragma once

namespace ble_maint {

/// Path that sets or changes the maintenance password over Wi-Fi.
constexpr char kBlePasswordPath[] = "/api/maintenance/ble-password";

/// Error code: the body is not a request this endpoint understands.
constexpr char kErrorBadRequest[] = "bad_request";

/// Error code: the request has no new password.
constexpr char kErrorPasswordMissing[] = "password_missing";

/// Error code: the new password breaks the rules of the password.
constexpr char kErrorPasswordInvalid[] = "password_invalid";

/// Error code: the current password breaks the rules of the password.
constexpr char kErrorCurrentInvalid[] = "current_invalid";

/// Error code: a password exists and the request gave no current one.
constexpr char kErrorAlreadySet[] = "password_already_set";

/// Error code: the current password given is not the stored one.
constexpr char kErrorWrongCurrent[] = "wrong_current";

/// Error code: too many failures, the client must wait.
constexpr char kErrorWaiting[] = "wait";

/// Error code: the stored record could not be read.
constexpr char kErrorStoreRead[] = "store_read_failed";

/// Error code: the new record could not be built.
constexpr char kErrorRecordFailed[] = "record_failed";

/// Error code: the new record could not be saved.
constexpr char kErrorStoreWrite[] = "store_write_failed";

/// Error code: the stored record is corrupt and nobody is at the board.
constexpr char kErrorRecordCorrupt[] = "record_corrupt";

/// Error code: the stored record is of a newer version and nobody is at the
/// board.
constexpr char kErrorRecordNewer[] = "newer_record";

/// Status text of an accepted password.
constexpr char kStatusStored[] = "stored";

/// Name of the member that tells how long the client must wait.
constexpr char kRetryAfterField[] = "retry_after_ms";

}  // namespace ble_maint
