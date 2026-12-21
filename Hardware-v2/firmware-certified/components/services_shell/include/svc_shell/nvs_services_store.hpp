// uses-cert: stamp-file GOLD 6B39-0A34-4B36-291C
/// @file
/// The key-value port of the services over NVS. It reuses the blob store of
/// the boot shell, in the namespace of the services only.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <vector>

#include "boot_shell/esp_nvs_api.hpp"
#include "boot_shell/nvs_blob_store.hpp"
#include "svc/key_value_store.hpp"

namespace svc_shell {

/// The port error that a failed blob read stands for.
[[nodiscard]] svc::StoreError readErrorOf(boot_shell::BlobError error) noexcept;

/// Byte values of the services in NVS. The namespace is fixed here.
// uses-cert: stamp GOLD 33A8-1976-92C1-ED0C
class NvsServicesStore final : public svc::IKeyValueStore {
public:
    /// Works through the NVS seam, which must outlive the store.
    explicit NvsServicesStore(boot_shell::IEspNvsApi& nvs) noexcept;

    /// The bytes stored under the key, or nothing when the key holds none.
    [[nodiscard]] std::expected<std::optional<std::vector<std::uint8_t>>,
                                svc::StoreError>
    read(const char* key) const override;

    /// Stores the bytes and makes them durable; refuses a value longer
    /// than kServicesBlobMaxBytes without touching the storage.
    [[nodiscard]] std::expected<void, svc::StoreError> write(
        const char* key, std::span<const std::uint8_t> bytes) override;

private:
    boot_shell::NvsBlobStore blobs_;
};

}  // namespace svc_shell
