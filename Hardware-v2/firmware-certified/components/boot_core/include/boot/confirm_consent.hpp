// uses-cert: stamp-file GOLD 9903-D334-7F08-0445
/// @file
/// The consent to confirm the running image, and the port that keeps it.
#pragma once

#include <cstdint>
#include <expected>
#include <string_view>

namespace boot {

/// Whether the owner consents to confirm the image that is running.
enum class ConfirmConsent : std::uint8_t { Withheld, Granted };

/// Who gave the consent in force; None while it is Withheld.
enum class ConsentSource : std::uint8_t { None, Owner, Site };

/// Why the consent could not be changed.
enum class ConsentError : std::uint8_t { StoreFailed, RefusedByOwner };

/// Consent for the running image, for one boot: every boot starts Withheld.
// uses-cert: stamp GOLD E710-65E0-3ED1-34AA
class IConfirmConsent {
public:
    /// Lets the concrete keeper release its resources.
    virtual ~IConfirmConsent() = default;

    /// Consent for the running image; Withheld unless it was given for it.
    [[nodiscard]] virtual ConfirmConsent consent() const = 0;

    /// Who gave the consent that is in force.
    [[nodiscard]] virtual ConsentSource source() const = 0;

    /// Gives the consent of the owner for the running image. It confirms
    /// nothing, and it undoes an earlier no of the owner.
    [[nodiscard]] virtual std::expected<void, ConsentError>
    grant() = 0;

    /// Gives the consent on the yes of the release site. A no of the owner
    /// given in this boot wins: it fails with RefusedByOwner and changes
    /// nothing.
    [[nodiscard]] virtual std::expected<void, ConsentError>
    grantFromSite() = 0;

    /// Takes the consent back: the no of the owner. It is Withheld
    /// afterwards even when the storage fails.
    [[nodiscard]] virtual std::expected<void, ConsentError>
    withdraw() = 0;
};

/// Name of the consent in JSON.
[[nodiscard]] std::string_view consentName(ConfirmConsent consent) noexcept;

/// Name of the source of the consent in JSON.
[[nodiscard]] std::string_view consentSourceName(
    ConsentSource source) noexcept;

}  // namespace boot
