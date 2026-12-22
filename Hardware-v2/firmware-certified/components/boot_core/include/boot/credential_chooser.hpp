// uses-cert: stamp-file GOLD D5DE-F67B-8BC5-4BAE
/// @file
/// Choice between the production and the safe Wi-Fi credentials.
#pragma once

#include <cstdint>
#include <expected>

#include "boot/credential_origin.hpp"
#include "boot/wifi_credential_source.hpp"
#include "boot/wifi_credentials.hpp"

namespace boot {

/// How an attempt to join the network ended.
enum class AttemptOutcome : std::uint8_t { Joined, Failed };

/// Whether the last command changed the store the credentials come from.
enum class CredentialsChange : std::uint8_t { Unchanged, Changed };

/// Starts from the production credentials, or from the safe ones when the
/// production has none. After kCredentialSwitchAfterFailures failed attempts
/// in a row it moves to the other store, if that has valid credentials, and
/// so on for ever: a valid but wrong password never hides the other store.
/// Both stores are only read.
// uses-cert: stamp GOLD E718-CDA5-F714-D0C0
class CredentialChooser final : public IWifiCredentialSource {
public:
    /// Both sources must outlive this one.
    CredentialChooser(const IWifiCredentialSource& production,
                      const IWifiCredentialSource& safe) noexcept;

    /// Counts a failed attempt, or keeps the store that has just joined.
    void observe(AttemptOutcome outcome) noexcept;

    /// Whether the last observe moved to the other store.
    [[nodiscard]] CredentialsChange change() const noexcept;

    /// The credentials of the store in use; those of the other one while the
    /// store in use has none.
    [[nodiscard]] std::expected<WifiCredentials, CredError> read()
        const override;

    /// The store read() answers from.
    [[nodiscard]] CredentialOrigin origin() const noexcept;

private:
    [[nodiscard]] const IWifiCredentialSource& sourceOf(
        CredentialOrigin origin) const noexcept;
    void switchStore() noexcept;

    const IWifiCredentialSource& production_;
    const IWifiCredentialSource& safe_;
    std::uint32_t failures_ = 0;
    CredentialOrigin origin_ = CredentialOrigin::Production;
    CredentialsChange change_ = CredentialsChange::Unchanged;
};

}  // namespace boot
