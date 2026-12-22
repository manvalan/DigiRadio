// uses-cert: stamp-file GOLD CBE0-93B8-2734-4F85
/// @file
/// Sink that saves the credentials and announces the new ones.
#pragma once

#include <expected>

#include "boot/credential_revision_cell.hpp"
#include "boot/wifi_credential_sink.hpp"
#include "boot/wifi_credentials.hpp"

namespace boot {

/// Saves through another sink and, when that works, advances the revision, so
/// that the new credentials are used without a restart.
// uses-cert: stamp GOLD D32A-EF98-79F3-462E
class AnnouncingCredentialSink final : public IWifiCredentialSink {
public:
    /// The sink and the cell must outlive this one.
    AnnouncingCredentialSink(IWifiCredentialSink& inner,
                             CredentialRevisionCell& revisions) noexcept;

    /// The outcome of the inner sink.
    [[nodiscard]] std::expected<void, CredError> save(
        const WifiCredentials& credentials) override;

private:
    IWifiCredentialSink& inner_;
    CredentialRevisionCell& revisions_;
};

}  // namespace boot
