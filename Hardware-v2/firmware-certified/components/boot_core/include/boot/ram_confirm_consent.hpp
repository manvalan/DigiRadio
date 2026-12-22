// uses-cert: stamp-file GOLD A12C-3A93-DE18-5E2B
/// @file
/// Consent to confirm, kept in RAM for one boot.
#pragma once

#include <atomic>
#include <expected>

#include "boot/confirm_consent.hpp"

namespace boot {

/// Keeps the consent in RAM only, so that it lives for one boot: a restart, a
/// rollback or a new upload of any binary starts Withheld. It is given only
/// once the hour and the checks are matured, and the confirmation follows at
/// once, so nothing has to outlive the boot.
// uses-cert: stamp GOLD 62B6-2A9D-65E8-1E39
class RamConfirmConsent final : public IConfirmConsent {
public:
    /// The consent given in this boot; Withheld until it is given.
    [[nodiscard]] ConfirmConsent consent() const override;

    /// Gives the consent. It never fails.
    [[nodiscard]] std::expected<void, ConsentError> grant() override;

    /// Takes the consent back. It never fails.
    [[nodiscard]] std::expected<void, ConsentError> withdraw() override;

private:
    std::atomic<ConfirmConsent> consent_ = ConfirmConsent::Withheld;
};

}  // namespace boot
