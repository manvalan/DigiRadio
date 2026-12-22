// uses-cert: stamp-file GOLD E4DB-13F6-7D86-7FD0
/// @file
/// Names of the consent.

#include "boot/confirm_consent.hpp"

#include "boot/json_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 2DAB-6E18-F8DF-7B74
std::string_view consentName(ConfirmConsent consent) noexcept
{
    return consent == ConfirmConsent::Granted ? kJsonConsentGranted
                                              : kJsonConsentWithheld;
}

}  // namespace boot
