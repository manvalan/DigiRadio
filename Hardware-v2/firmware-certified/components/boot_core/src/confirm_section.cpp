// uses-cert: stamp-file GOLD E170-90C9-B51E-87DF
/// @file
/// Health section of the confirmation.

#include "boot/confirm_section.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace boot {

// uses-cert: stamp GOLD C673-CB88-7A6C-9045
ConfirmSection::ConfirmSection(ConfirmReadings readings,
                               const core::IMonotonicClock& clock) noexcept
    : readings_(readings), clock_(clock)
{
}

// uses-cert: stamp GOLD F462-5DB1-8172-9E8A
SectionName ConfirmSection::name() const
{
    return SectionName::fixed(kJsonConfirmField);
}

// uses-cert: stamp GOLD 5EC8-D313-B611-3BBF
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
    json.addText(kJsonConfirmRejectField,
                 rejectOutcomeName(readings_.progress.rejectOutcome()));
    return sectionValueOrNone(json.str());
}

}  // namespace boot
