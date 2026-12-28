// uses-cert: stamp-file GOLD 9840-72FD-6477-E02E
/// @file
/// The DAB varactor line of this firmware, in NVS.
#pragma once

#include <expected>

#include "boot_shell/esp_nvs_api.hpp"
#include "boot_shell/nvs_blob_store.hpp"
#include "radio/varactor_line.hpp"

namespace radio_shell {

/// Record "fe_dab" of the namespace dr_radio. A missing key reads Absent,
/// a record that does not decode Corrupt and a failed access Unreadable.
// uses-cert: stamp GOLD 96FD-F0C0-B7F8-7801
class NvsVaractorStore final : public radio::IVaractorStore {
public:
    /// The seam must outlive the store.
    explicit NvsVaractorStore(boot_shell::IEspNvsApi& nvs) noexcept;

    /// See the interface.
    [[nodiscard]] radio::VaractorRead read() const noexcept override;

    /// See the interface.
    [[nodiscard]] std::expected<void, radio::VaractorStoreError> save(
        const radio::VaractorLine& line) noexcept override;

    /// See the interface.
    [[nodiscard]] std::expected<void, radio::VaractorStoreError>
    erase() noexcept override;

private:
    boot_shell::NvsBlobStore blobs_;
};

}  // namespace radio_shell
