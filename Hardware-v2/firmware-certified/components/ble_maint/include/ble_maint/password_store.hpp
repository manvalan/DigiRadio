// uses-cert: stamp-file GOLD 82FA-1C0D-9BF1-01EF
/// @file
/// Seam over the place where the password record is kept.
#pragma once

#include <expected>
#include <optional>

#include "ble_maint/password_record.hpp"

namespace ble_maint {

/// Why the record could not be loaded or saved.
enum class StoreError {
    /// The stored bytes are not a valid record. They are left as they are.
    Corrupt,
    /// The storage could not be read.
    ReadFailed,
    /// The record could not be written or made durable; the old one stays.
    WriteFailed,
    /// The record was written by a newer firmware. It is left as it is.
    NewerVersion,
};

/// Keeps the password record across restarts.
// uses-cert: stamp GOLD A303-721C-A009-6837
class IPasswordStore {
public:
    /// Lets the concrete store release its resources.
    virtual ~IPasswordStore() = default;

    /// The stored record, or nothing when none was ever saved.
    [[nodiscard]] virtual std::expected<std::optional<PasswordRecord>,
                                        StoreError>
    load() const = 0;

    /// Replaces the stored record, all or nothing.
    [[nodiscard]] virtual std::expected<void, StoreError> save(
        const PasswordRecord& record) = 0;
};

}  // namespace ble_maint
