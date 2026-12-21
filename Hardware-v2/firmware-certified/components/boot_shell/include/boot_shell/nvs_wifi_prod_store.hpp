// uses-cert: stamp-file GOLD 926A-CC5B-FA88-4EA8
/// @file
/// Wi-Fi credentials of the production, kept in its own NVS namespace.
#pragma once

#include <expected>

#include "boot/wifi_credential_sink.hpp"
#include "boot/wifi_credential_source.hpp"
#include "boot_shell/nvs_blob_store.hpp"

namespace boot_shell {

/// Key of the credentials record in the production namespace.
constexpr char kWifiProdRecordKey[] = "creds";

/// Reads and writes the credentials as one record through the blob store,
/// which must work in the production namespace. The safe namespace is never
/// opened here, so the safe credentials stay as they are.
// uses-cert: stamp GOLD 72FC-F00A-5647-FB1C
class NvsWifiProdStore final : public boot::IWifiCredentialSource,
                               public boot::IWifiCredentialSink {
public:
    /// Works through the blob store, which must outlive this one.
    explicit NvsWifiProdStore(NvsBlobStore& blobs) noexcept;

    /// The stored credentials. Nothing stored is SsidMissing, so the next
    /// source is asked; a record that cannot be read or is corrupt is
    /// StoreUnavailable and is left as it is.
    [[nodiscard]] std::expected<boot::WifiCredentials, boot::CredError> read()
        const override;

    /// Stores the credentials as one record; the old record stays on failure.
    [[nodiscard]] std::expected<void, boot::CredError> save(
        const boot::WifiCredentials& credentials) override;

private:
    NvsBlobStore& blobs_;
};

}  // namespace boot_shell
