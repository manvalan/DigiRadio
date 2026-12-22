// uses-cert: stamp-file GOLD 70B4-300C-487C-3554
/// @file
/// Consent to confirm, kept in NVS with the fingerprint of the image.
#pragma once

#include <atomic>
#include <expected>

#include "boot/confirm_consent.hpp"
#include "boot_shell/esp_app_api.hpp"
#include "boot_shell/nvs_blob_store.hpp"

namespace boot_shell {

/// Stores the fingerprint of the image the consent was given for. The
/// consent is Granted only while that fingerprint is the running image's. It
/// erases nothing.
// uses-cert: stamp GOLD 7FEF-378E-CC2A-27DA
class NvsConfirmConsent final : public boot::IConfirmConsent {
public:
    /// Works through the seam and the blobs, which must outlive the keeper.
    NvsConfirmConsent(const IEspAppApi& app, NvsBlobStore& blobs) noexcept;

    /// Reads the stored fingerprint once NVS has started. A missing or
    /// unreadable one leaves the consent Withheld.
    void load();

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
    const IEspAppApi& app_;
    NvsBlobStore& blobs_;
    std::atomic<boot::ConfirmConsent> consent_ =
        boot::ConfirmConsent::Withheld;
};

}  // namespace boot_shell
