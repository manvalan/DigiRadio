// uses-cert: stamp-file GOLD A78A-C06E-F9E2-A0B2
/// @file
/// Health section of the confirmation.

#include "boot/confirm_section.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace boot {

// uses-cert: stamp GOLD 33BA-ED83-A646-8984
ConfirmSection::ConfirmSection(const AnalogOnWindow& window,
                               const IConfirmConsent& consent,
                               const core::IMonotonicClock& clock) noexcept
    : window_(window), consent_(consent), clock_(clock)
{
}

// uses-cert: stamp GOLD B3D1-DF97-6C23-D640
std::string_view ConfirmSection::name() const
{
    return kJsonConfirmField;
}

// uses-cert: stamp GOLD FBF5-82BC-108B-F691
std::optional<std::string> ConfirmSection::renderValue() const
{
    const core::Delay<core::s> matured = window_.matured(clock_.now());
    JsonObjectBuilder json;
    json.addNumber(kJsonConfirmWindowField,
                   static_cast<std::uint64_t>(matured.value()));
    json.addText(kJsonConfirmConsentField, consentName(consent_.consent()));
    return json.str();
}

}  // namespace boot
