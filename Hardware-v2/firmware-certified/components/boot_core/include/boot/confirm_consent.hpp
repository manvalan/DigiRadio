// uses-cert: stamp-file GOLD E1E0-7D1A-3042-D9E8
/// @file
/// The consent to confirm the running image, and the port that keeps it.
#pragma once

#include <cstdint>
#include <expected>
#include <string_view>

namespace boot {

/// Whether the owner consents to confirm the image that is running.
enum class ConfirmConsent : std::uint8_t { Withheld, Granted };

/// Why the consent could not be given.
enum class ConsentError : std::uint8_t { StoreFailed };

/// Consent for the running image only: a new image starts Withheld.
// uses-cert: stamp GOLD 92C1-EA1C-5B7F-5CD4
class IConfirmConsent {
public:
    /// Lets the concrete keeper release its resources.
    virtual ~IConfirmConsent() = default;

    /// Consent for the running image; Withheld unless it was given for it.
    [[nodiscard]] virtual ConfirmConsent consent() const = 0;

    /// Gives the consent for the running image. It confirms nothing.
    [[nodiscard]] virtual std::expected<void, ConsentError> grant() = 0;
};

/// Name of the consent in JSON.
[[nodiscard]] std::string_view consentName(ConfirmConsent consent) noexcept;

}  // namespace boot
