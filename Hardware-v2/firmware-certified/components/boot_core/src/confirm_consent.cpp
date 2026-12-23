// uses-cert: stamp-file GOLD C54A-2200-9024-1014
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

// uses-cert: stamp GOLD C5C2-4AA0-0F76-27BE
std::string_view consentSourceName(ConsentSource source) noexcept
{
    if (source == ConsentSource::Owner) {
        return kJsonConsentFromLocal;
    }
    return source == ConsentSource::Site ? kJsonConsentFromSite
                                         : kJsonConsentFromNone;
}

}  // namespace boot
