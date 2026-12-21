// uses-cert: stamp-file GOLD 2FA7-8729-366C-4428
/// @file
/// The key-value port of the services over NVS. It reuses the blob store of
/// the boot shell, in the namespace of the services only.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <vector>

#include "boot_shell/esp_nvs_api.hpp"
#include "boot_shell/nvs_blob_store.hpp"
#include "svc/key_value_store.hpp"

namespace svc_shell {

/// The port error that a failed blob read stands for.
[[nodiscard]] svc::StoreError readErrorOf(boot_shell::BlobError error) noexcept;

/// Byte values of the services in NVS. The namespace is fixed here.
// uses-cert: stamp GOLD 1DC0-3E2A-92CE-A9EE
class NvsServicesStore final {
public:
    /// Works through the NVS seam, which must outlive the store.
    explicit NvsServicesStore(boot_shell::IEspNvsApi& nvs) noexcept;

    /// The bytes stored under the key, or nothing when the key holds none.
    [[nodiscard]] std::expected<std::optional<std::vector<std::uint8_t>>,
                                svc::StoreError>
    read(const char* key) const;

private:
    boot_shell::NvsBlobStore blobs_;
};

}  // namespace svc_shell
