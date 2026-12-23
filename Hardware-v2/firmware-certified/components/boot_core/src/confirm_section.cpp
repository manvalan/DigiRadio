// uses-cert: stamp-file GOLD 0F1E-BF14-48D7-6D4A
/// @file
/// Health section of the confirmation.

#include "boot/confirm_section.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace boot {

// uses-cert: stamp GOLD E845-1217-9A2A-E509
ConfirmSection::ConfirmSection(ConfirmReadings readings,
                               const core::IMonotonicClock& clock) noexcept
    : readings_(readings), clock_(clock)
{
}

// uses-cert: stamp GOLD 1E67-3B59-6ADF-C82E
SectionName ConfirmSection::name() const
{
    return SectionName::fixed(kJsonConfirmField);
}

// uses-cert: stamp GOLD 742C-B39F-B874-8EEB
std::optional<SectionValue> ConfirmSection::renderValue() const
{
    const core::Delay<core::s> matured = readings_.window.matured(clock_.now());
    JsonObjectBuilder json;
    json.addNumber(kJsonConfirmWindowField,
                   static_cast<std::uint64_t>(matured.value()));
    json.addText(kJsonConfirmConsentField,
                 consentName(readings_.consent.consent()));
    json.addText(kJsonConfirmConsentFromField,
                 consentSourceName(readings_.consent.source()));
    json.addText(kJsonConfirmStableWriteField,
                 stableWriteName(readings_.stability.write()));
    json.addText(kJsonConfirmSiteField,
                 siteAnswerName(readings_.site.answer()));
    return sectionValueOrNone(json.str());
}

}  // namespace boot
