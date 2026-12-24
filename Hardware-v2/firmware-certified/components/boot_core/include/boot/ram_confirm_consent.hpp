// uses-cert: stamp-file GOLD 2328-1ED1-CAB8-4FE1
/// @file
/// Consent to confirm, kept in RAM for one boot.
#pragma once

#include <atomic>
#include <cstdint>
#include <expected>

#include "boot/confirm_consent.hpp"

namespace boot {

/// Keeps the consent in RAM only, so that it lives for one boot: a restart, a
/// rollback or a new upload of any binary starts Withheld. It is given only
/// once the hour and the checks are matured, and the confirmation follows at
/// once, so nothing has to outlive the boot. The no of the owner is kept the
/// same way, and it wins over the site until the owner says yes.
// uses-cert: stamp GOLD 84DE-C8B7-23E9-F935
class RamConfirmConsent final : public IConfirmConsent {
public:
    /// The consent given in this boot; Withheld until it is given.
    [[nodiscard]] ConfirmConsent consent() const override;

    /// Who gave the consent in force.
    [[nodiscard]] ConsentSource source() const override;

    /// Release only when the site gave it.
    [[nodiscard]] ConsentScope scope() const override;

    /// Gives the consent of the owner. It never fails.
    [[nodiscard]] std::expected<void, ConsentError> grant() override;

    /// Gives the consent of the site, unless the owner has said no.
    [[nodiscard]] std::expected<void, ConsentError> grantFromSite(
        ConsentScope scope) override;

    /// Takes the consent back. It never fails.
    [[nodiscard]] std::expected<void, ConsentError> withdraw() override;

private:
    /// What has been said of the running image in this boot.
    enum class Word : std::uint8_t {
        Unspoken,
        OwnerGranted,
        SiteGranted,
        SiteReleased,
        OwnerRefused
    };

    std::atomic<Word> word_ = Word::Unspoken;
};

}  // namespace boot
