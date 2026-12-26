// uses-cert: stamp-file GOLD C8B7-2B53-7BBB-5FC2
/// @file
/// Consent to confirm, kept in RAM for one boot.
#pragma once

#include <atomic>
#include <cstdint>
#include <expected>
#include <optional>

#include "boot/confirm_consent.hpp"

namespace boot {

/// Keeps the consent in RAM only, so that it lives for one boot: a restart, a
/// rollback or a new upload of any binary starts Withheld. It is given only
/// once the hour and the checks are matured, and the confirmation follows at
/// once, so nothing has to outlive the boot. The no of the owner is kept the
/// same way, and it wins over the site until the owner says yes.
// uses-cert: stamp GOLD 6BAD-F04E-F4A8-C211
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

    /// Follows the site, unless the owner has spoken.
    [[nodiscard]] std::expected<void, ConsentError> followSite(
        std::optional<ConsentScope> scope) override;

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

    /// The word of the site for this answer: Unspoken when there is none.
    [[nodiscard]] static Word siteWordOf(
        std::optional<ConsentScope> scope) noexcept;

    /// Whether the word is the site's to change: the owner's never is.
    [[nodiscard]] static bool isSiteWord(Word word) noexcept;

    std::atomic<Word> word_ = Word::Unspoken;
};

}  // namespace boot
