// uses-cert: stamp-file GOLD 79D8-B9F2-C67B-98FB
/// @file
/// Health section of the confirmation.

#include "boot/confirm_section.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace boot {

// uses-cert: stamp GOLD FAA1-3625-0EEE-0E51
ConfirmSection::ConfirmSection(const AnalogOnWindow& window,
                               const IConfirmConsent& consent,
                               const core::IMonotonicClock& clock,
                               const StabilityRecord& stability) noexcept
    : window_(window), consent_(consent), clock_(clock),
      stability_(stability)
{
}

// uses-cert: stamp GOLD 3AA5-BD2E-4E4E-B148
SectionName ConfirmSection::name() const
{
    return SectionName::fixed(kJsonConfirmField);
}

// uses-cert: stamp GOLD 9682-7C25-BAB2-83F8
std::optional<SectionValue> ConfirmSection::renderValue() const
{
    const core::Delay<core::s> matured = window_.matured(clock_.now());
    JsonObjectBuilder json;
    json.addNumber(kJsonConfirmWindowField,
                   static_cast<std::uint64_t>(matured.value()));
    json.addText(kJsonConfirmConsentField, consentName(consent_.consent()));
    json.addText(kJsonConfirmStableWriteField,
                 stableWriteName(stability_.write()));
    return sectionValueOrNone(json.str());
}

}  // namespace boot
