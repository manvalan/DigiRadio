// uses-cert: stamp-file GOLD 4A81-E8A6-9ACA-7D73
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
// uses-cert: stamp GOLD AC23-26A9-19AF-7390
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
