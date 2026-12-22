// uses-cert: stamp-file GOLD 8607-3CCC-C0EC-FC04
/// @file
/// Health section of the confirmation.

#include "boot/confirm_section.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace boot {

// uses-cert: stamp GOLD 76DB-76EF-A9F0-9376
ConfirmSection::ConfirmSection(const AnalogOnWindow& window,
                               const IConfirmConsent& consent,
                               const core::IMonotonicClock& clock) noexcept
    : window_(window), consent_(consent), clock_(clock)
{
}

// uses-cert: stamp GOLD D117-768C-DD38-BED7
SectionName ConfirmSection::name() const
{
    return SectionName::fixed(kJsonConfirmField);
}

// uses-cert: stamp GOLD 1EC6-FDA8-7AC4-39A8
std::optional<SectionValue> ConfirmSection::renderValue() const
{
    const core::Delay<core::s> matured = window_.matured(clock_.now());
    JsonObjectBuilder json;
    json.addNumber(kJsonConfirmWindowField,
                   static_cast<std::uint64_t>(matured.value()));
    json.addText(kJsonConfirmConsentField, consentName(consent_.consent()));
    return sectionValueOrNone(json.str());
}

}  // namespace boot
