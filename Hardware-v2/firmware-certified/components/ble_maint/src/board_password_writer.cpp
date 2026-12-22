// uses-cert: stamp-file GOLD 77AD-B2C2-89D7-FF2E
/// @file
/// Secret first, record second, and the secret back when something fails.

#include "ble_maint/board_password_writer.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 8C31-C005-9E9E-ADB4
BoardPasswordWriter::BoardPasswordWriter(
    const BoardPasswordParts& parts) noexcept
    : parts_(parts)
{
}

// uses-cert: stamp GOLD 5167-6EA6-F3BE-B019
std::expected<void, StoreError> BoardPasswordWriter::save(
    const PasswordRecord& record, const boot::BoardApPassphrase& passphrase)
{
    const auto previous = parts_.current.read();
    if (!previous &&
        previous.error() == boot::ApSecretError::StoreUnavailable) {
        return std::unexpected(StoreError::ReadFailed);
    }
    if (!parts_.sink.save(passphrase)) {
        restore(previous);
        return std::unexpected(StoreError::WriteFailed);
    }
    const auto saved = parts_.records.save(record);
    if (!saved) {
        restore(previous);
    }
    return saved;
}

/// The request fails whatever these calls answer, so their answers are not
/// used: there is nothing left to undo them with.
// uses-cert: stamp GOLD 87DC-DF86-97FB-B441
void BoardPasswordWriter::restore(
    const std::expected<boot::BoardApPassphrase, boot::ApSecretError>&
        previous)
{
    if (previous) {
        static_cast<void>(parts_.sink.save(*previous));
        return;
    }
    static_cast<void>(parts_.sink.erase());
}

}  // namespace ble_maint
