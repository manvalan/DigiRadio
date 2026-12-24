// uses-cert: stamp-file GOLD 29BE-6767-0473-D5C7
/// @file
/// The antenna capacitors, in NVS.
#pragma once

#include <expected>
#include <optional>

#include "boot_shell/esp_nvs_api.hpp"
#include "boot_shell/nvs_blob_store.hpp"
#include "radio/antenna_store.hpp"

namespace radio_shell {

/// Records "ant_fm" and "ant_dab" of the namespace dr_radio.
// uses-cert: stamp GOLD E8BD-2D84-7178-A70C
class NvsAntennaCapStore final : public radio::IAntennaCapStore {
public:
    /// The seam must outlive the store.
    explicit NvsAntennaCapStore(boot_shell::IEspNvsApi& nvs) noexcept;

    /// See the interface.
    [[nodiscard]] std::optional<radio::AntennaCapacitor> load(
        radio::Band band) const override;

    /// See the interface.
    [[nodiscard]] std::expected<void, radio::AntennaStoreError> save(
        radio::Band band, radio::AntennaCapacitor capacitor) override;

private:
    boot_shell::NvsBlobStore blobs_;
};

}  // namespace radio_shell
