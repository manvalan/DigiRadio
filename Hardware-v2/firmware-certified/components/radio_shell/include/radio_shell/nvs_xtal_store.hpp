// uses-cert: stamp-file GOLD A59D-B6D9-998E-FF9D
/// @file
/// The crystal record of this firmware, in NVS.
#pragma once

#include <expected>

#include "boot_shell/esp_nvs_api.hpp"
#include "boot_shell/nvs_blob_store.hpp"
#include "radio/xtal_stores.hpp"

namespace radio_shell {

/// Record "xtal" of the namespace dr_radio. A missing key reads Absent, a
/// record that does not decode Corrupt and a failed access Unreadable.
// uses-cert: stamp GOLD 01ED-F714-04A6-F9F5
class NvsXtalStore final : public radio::IXtalStore {
public:
    /// The seam must outlive the store.
    explicit NvsXtalStore(boot_shell::IEspNvsApi& nvs) noexcept;

    /// See the interface.
    [[nodiscard]] radio::RecordRead read() const noexcept override;

    /// See the interface.
    [[nodiscard]] std::expected<void, radio::XtalError> save(
        const radio::PowerUpParams& params) noexcept override;

    /// See the interface: the key xtal only.
    [[nodiscard]] std::expected<void, radio::XtalError> erase() noexcept
        override;

private:
    boot_shell::NvsBlobStore blobs_;
};

}  // namespace radio_shell
