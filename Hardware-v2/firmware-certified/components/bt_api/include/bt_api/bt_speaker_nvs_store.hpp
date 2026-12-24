// uses-cert: stamp-file GOLD 250F-6504-E657-47FA
/// @file
/// The saved speaker in NVS.
#pragma once

#include <expected>
#include <optional>

#include "boot_shell/nvs_blob_store.hpp"
#include "bt1058/bt_last_speaker.hpp"

namespace bt_api {

/// Keeps one speaker under kSpeakerKey of its namespace. A missing, broken
/// or unknown blob is no speaker, never an error that blocks.
// uses-cert: stamp GOLD A3ED-EFF7-21C2-F81D
class BtSpeakerNvsStore final : public bt1058::IBtLastSpeaker {
public:
    /// Works in the namespace of the Bluetooth, which outlives the store.
    BtSpeakerNvsStore(boot_shell::IEspNvsApi& nvs,
                      const char* nameSpace) noexcept;

    /// The saved speaker, nothing when none is.
    [[nodiscard]] std::expected<std::optional<bt1058::BtSavedSpeaker>,
                                boot_shell::BlobError>
    saved() const;

    /// Keeps the speaker, its name cut at kSpeakerNameMax bytes.
    [[nodiscard]] std::expected<void, boot_shell::BlobError> write(
        const bt1058::BtSavedSpeaker& speaker);

    /// Forgets the speaker; no error when there is none.
    [[nodiscard]] std::expected<void, boot_shell::BlobError> erase();

    /// Address of the saved speaker.
    [[nodiscard]] std::optional<bt1058::BtMac> address() const override;

private:
    boot_shell::NvsBlobStore blobs_;
};

}  // namespace bt_api
