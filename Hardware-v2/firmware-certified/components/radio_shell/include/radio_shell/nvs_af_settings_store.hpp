// uses-cert: stamp-file GOLD 51C7-26E1-6ECC-5B25
/// @file
/// The settings of following, in NVS.
#pragma once

#include <expected>
#include <optional>

#include "boot_shell/esp_nvs_api.hpp"
#include "boot_shell/nvs_blob_store.hpp"
#include "radio/af_settings.hpp"

namespace radio_shell {

/// Record "af" of the namespace dr_radio.
// uses-cert: stamp GOLD BD65-F86C-1FE6-2391
class NvsAfSettingsStore final : public radio::IAfSettingsStore {
public:
    /// The seam must outlive the store.
    explicit NvsAfSettingsStore(boot_shell::IEspNvsApi& nvs) noexcept;

    [[nodiscard]] std::optional<radio::AfSettingsNow> load() const override;

    [[nodiscard]] std::expected<void, radio::AfStoreError> save(
        const radio::AfSettingsNow& settings) override;

private:
    boot_shell::NvsBlobStore blobs_;
};

}  // namespace radio_shell
