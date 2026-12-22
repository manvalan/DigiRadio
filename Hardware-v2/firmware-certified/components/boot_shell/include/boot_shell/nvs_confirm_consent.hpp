// uses-cert: stamp-file GOLD E9C7-2DCD-BD38-E15F
/// @file
/// Consent to confirm, kept in NVS with the fingerprint of the image.
#pragma once

#include <atomic>
#include <expected>

#include "boot/boot_state_query.hpp"
#include "boot/confirm_consent.hpp"
#include "boot_shell/esp_app_api.hpp"
#include "boot_shell/nvs_blob_store.hpp"

namespace boot_shell {

/// Stores the fingerprint of the image the consent was given for. On an
/// image that is not yet confirmed the consent lives for one boot: the stored
/// fingerprint is only a trace and never gives it back. It erases nothing.
// uses-cert: stamp GOLD 2657-4DFE-1B3B-169B
class NvsConfirmConsent final : public boot::IConfirmConsent {
public:
    /// Works through the seam and the blobs, which must outlive the keeper.
    NvsConfirmConsent(const IEspAppApi& app, NvsBlobStore& blobs) noexcept;

    /// Takes the consent of this boot, once NVS has started. Only a Valid
    /// image reads it from the stored fingerprint; any other starts Withheld,
    /// as does a missing or unreadable fingerprint.
    void load(boot::BootImageState running);

    /// The consent last loaded or given, without any storage access.
    [[nodiscard]] boot::ConfirmConsent consent() const override;

    /// Stores the fingerprint of the running image.
    [[nodiscard]] std::expected<void, boot::ConsentError>
    grant() override;

    /// Withholds at once, then overwrites the stored fingerprint with a mark
    /// that matches no image.
    [[nodiscard]] std::expected<void, boot::ConsentError>
    withdraw() override;

private:
    [[nodiscard]] bool isStoredForRunningImage() const;

    const IEspAppApi& app_;
    NvsBlobStore& blobs_;
    std::atomic<boot::ConfirmConsent> consent_ =
        boot::ConfirmConsent::Withheld;
};

}  // namespace boot_shell
