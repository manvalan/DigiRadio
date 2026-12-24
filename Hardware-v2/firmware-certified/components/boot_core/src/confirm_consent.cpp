// uses-cert: stamp-file GOLD E119-836F-BB54-3FA4
/// @file
/// Names of the consent.

#include "boot/confirm_consent.hpp"

#include "boot/json_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD B060-A231-9B99-6661
std::string_view consentName(ConfirmConsent consent) noexcept
{
    return consent == ConfirmConsent::Granted ? kJsonConsentGranted
                                              : kJsonConsentWithheld;
}

// uses-cert: stamp GOLD 2DAE-2E73-CC95-FA48
std::string_view consentSourceName(ConsentSource source) noexcept
{
    if (source == ConsentSource::Owner) {
        return kJsonConsentFromLocal;
    }
    return source == ConsentSource::Site ? kJsonConsentFromSite
                                         : kJsonConsentFromNone;
}

}  // namespace boot
