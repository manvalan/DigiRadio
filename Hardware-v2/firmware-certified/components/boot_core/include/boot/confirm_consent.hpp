// uses-cert: stamp-file GOLD 89DE-9F4E-CCF4-8E01
/// @file
/// The consent to confirm the running image, and the port that keeps it.
#pragma once

#include <cstdint>
#include <expected>
#include <string_view>

namespace boot {

/// Whether the owner consents to confirm the image that is running.
enum class ConfirmConsent : std::uint8_t { Withheld, Granted };

/// Why the consent could not be changed.
enum class ConsentError : std::uint8_t { StoreFailed };

/// Consent for the running image, for one boot: every boot starts Withheld.
// uses-cert: stamp GOLD 4C30-3EC8-5CBB-CEE6
class IConfirmConsent {
public:
    /// Lets the concrete keeper release its resources.
    virtual ~IConfirmConsent() = default;

    /// Consent for the running image; Withheld unless it was given for it.
    [[nodiscard]] virtual ConfirmConsent consent() const = 0;

    /// Gives the consent for the running image. It confirms nothing.
    [[nodiscard]] virtual std::expected<void, ConsentError>
    grant() = 0;

    /// Takes the consent back. It is Withheld afterwards even when the
    /// storage fails.
    [[nodiscard]] virtual std::expected<void, ConsentError>
    withdraw() = 0;
};

/// Name of the consent in JSON.
[[nodiscard]] std::string_view consentName(ConfirmConsent consent) noexcept;

}  // namespace boot
