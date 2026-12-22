// uses-cert: stamp-file GOLD 3913-46E0-C658-FFCD
/// @file
/// Writes the two records of the password of the board, both or neither.
#pragma once

#include <expected>

#include "ble_maint/password_record.hpp"
#include "ble_maint/password_store.hpp"
#include "boot/board_ap_secret.hpp"

namespace ble_maint {

/// Where the two records live. Every member must outlive the writer.
// uses-cert: stamp GOLD 1D58-83EA-2F7C-CD95
struct BoardPasswordParts {
    /// Record of the maintenance link: the SRP verifier.
    IPasswordStore& records;
    /// The access point secret stored now, to put it back.
    const boot::IBoardApSecret& current;
    /// Where the access point secret is written.
    boot::IBoardApSecretSink& sink;
};

/// Writes the access point secret first, then the record of the maintenance
/// link. When either write fails the secret goes back to what it was, so
/// that a refused request leaves nothing new. A power cut between the two
/// writes leaves the new secret with the old record: the same request, sent
/// again, completes it.
// uses-cert: stamp GOLD 5853-04F9-336E-81CA
class BoardPasswordWriter final {
public:
    /// Writes through the given parts.
    explicit BoardPasswordWriter(const BoardPasswordParts& parts) noexcept;

    /// Stores both. ReadFailed when the secret stored now cannot be read, and
    /// then nothing is written; WriteFailed when a write fails.
    [[nodiscard]] std::expected<void, StoreError> save(
        const PasswordRecord& record,
        const boot::BoardApPassphrase& passphrase);

private:
    void restore(
        const std::expected<boot::BoardApPassphrase, boot::ApSecretError>&
            previous);

    BoardPasswordParts parts_;
};

}  // namespace ble_maint
