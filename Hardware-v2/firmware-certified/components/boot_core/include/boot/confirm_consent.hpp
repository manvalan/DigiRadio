// uses-cert: stamp-file GOLD 37BD-17D6-6C8B-B0D9
/// @file
/// The consent to confirm the running image, and the port that keeps it.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <string_view>

namespace boot {

/// Whether the owner consents to confirm the image that is running.
enum class ConfirmConsent : std::uint8_t { Withheld, Granted };

/// Who gave the consent in force; None while it is Withheld.
enum class ConsentSource : std::uint8_t { None, Owner, Site };

/// What the consent in force allows. Trial: the image confirms after the
/// full hour, as every image the owner is trying. Release: the owner has
/// already tried it, and it confirms after the short window. Trial unless
/// the site gave Release.
enum class ConsentScope : std::uint8_t { Trial, Release };

/// Why the consent could not be changed.
enum class ConsentError : std::uint8_t { StoreFailed, RefusedByOwner };

/// Consent for the running image, for one boot: every boot starts Withheld.
// uses-cert: stamp GOLD 74B9-6AA8-2DD7-FDB2
class IConfirmConsent {
public:
    /// Lets the concrete keeper release its resources.
    virtual ~IConfirmConsent() = default;

    /// Consent for the running image; Withheld unless it was given for it.
    [[nodiscard]] virtual ConfirmConsent consent() const = 0;

    /// Who gave the consent that is in force.
    [[nodiscard]] virtual ConsentSource source() const = 0;

    /// What the consent in force allows; Trial while it is Withheld.
    [[nodiscard]] virtual ConsentScope scope() const = 0;

    /// Whether the owner said no in this boot and has not said yes since:
    /// then no yes of the site can give the consent.
    [[nodiscard]] virtual bool refusedByOwner() const = 0;

    /// Gives the consent of the owner for the running image. It confirms
    /// nothing, and it undoes an earlier no of the owner.
    [[nodiscard]] virtual std::expected<void, ConsentError>
    grant() = 0;

    /// Follows the last answer of the release site: the consent with the
    /// scope it read, or none when the site gives no yes any more. A word of
    /// the owner given in this boot wins: a yes stays, and a no fails with
    /// RefusedByOwner; neither is changed.
    [[nodiscard]] virtual std::expected<void, ConsentError>
    followSite(std::optional<ConsentScope> scope) = 0;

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
