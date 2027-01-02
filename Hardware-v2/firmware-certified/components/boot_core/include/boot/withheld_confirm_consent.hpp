// uses-cert: stamp-file GOLD E408-F0E7-313D-81B8
/// @file
/// The consent of the trial image: never given, so it never confirms.
#pragma once

#include <expected>
#include <optional>

#include "boot/confirm_consent.hpp"

namespace boot {

/// Consent that stays Withheld whatever the owner or the site say: the
/// image of a trial (DIGIRADIO_TRIAL_BLE) must never confirm itself, so any
/// restart takes the board back to the safe image. Giving it fails with
/// StoreFailed; taking it back, or a site with no yes, changes nothing.
// uses-cert: stamp GOLD 603D-51B3-27A7-1214
class WithheldConfirmConsent final : public IConfirmConsent {
public:
    /// Withheld.
    [[nodiscard]] ConfirmConsent consent() const override;

    /// Nobody.
    [[nodiscard]] ConsentSource source() const override;

    /// Trial.
    [[nodiscard]] ConsentScope scope() const override;

    /// No: the image refuses, not the owner.
    [[nodiscard]] bool refusedByOwner() const override;

    /// Refused with StoreFailed.
    [[nodiscard]] std::expected<void, ConsentError> grant() override;

    /// A yes of the site is refused with StoreFailed; no yes is accepted.
    [[nodiscard]] std::expected<void, ConsentError> followSite(
        std::optional<ConsentScope> scope) override;

    /// Accepted: the consent is withheld already.
    [[nodiscard]] std::expected<void, ConsentError> withdraw() override;
};

}  // namespace boot
