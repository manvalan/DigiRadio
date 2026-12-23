// uses-cert: stamp-file GOLD 06A6-1F8A-57BA-26CC
/// @file
/// Health section of the confirmation.

#include "boot/confirm_section.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace boot {

// uses-cert: stamp GOLD 9B77-52CD-1293-6052
ConfirmSection::ConfirmSection(ConfirmReadings readings,
                               const core::IMonotonicClock& clock) noexcept
    : readings_(readings), clock_(clock)
{
}

// uses-cert: stamp GOLD D2FA-8EBA-7176-FED4
SectionName ConfirmSection::name() const
{
    return SectionName::fixed(kJsonConfirmField);
}

// uses-cert: stamp GOLD CA74-5A3F-FA62-1961
std::optional<SectionValue> ConfirmSection::renderValue() const
{
    const core::Delay<core::s> matured = readings_.window.matured(clock_.now());
    JsonObjectBuilder json;
    json.addNumber(kJsonConfirmWindowField,
                   static_cast<std::uint64_t>(matured.value()));
    json.addText(kJsonConfirmConsentField,
                 consentName(readings_.consent.consent()));
    json.addText(kJsonConfirmStableWriteField,
                 stableWriteName(readings_.stability.write()));
    json.addText(kJsonConfirmSiteField,
                 siteAnswerName(readings_.site.answer()));
    json.addText(kJsonConfirmFaultField,
                 confirmFaultName(readings_.progress.fault()));
    return sectionValueOrNone(json.str());
}

}  // namespace boot
