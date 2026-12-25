// uses-cert: stamp-file GOLD BD9F-7A45-C2B0-D512
/// @file
/// Health section of the confirmation.

#include "boot/confirm_section.hpp"

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "boot/trial_snapshot.hpp"

namespace boot {

namespace {

/// The scope of the consent and what the trial waits for.
// uses-cert: stamp GOLD D929-C6B4-4B72-0411
void addTrialState(JsonObjectBuilder& json, const ConfirmReadings& readings,
                   core::Instant<core::ms> now)
{
    const bool release =
        readings.consent.scope() == ConsentScope::Release;
    json.addText(kJsonConfirmScopeField,
                 release ? kJsonScopeRelease : kJsonScopeTrial);
    const TrialSnapshot trial =
        trialSnapshot(readings.window, readings.progress, now);
    json.addText(kJsonConfirmWaitingField, trialWaitingName(trial.waiting));
}

}  // namespace

// uses-cert: stamp GOLD 1D6B-7856-A04C-B1B3
ConfirmSection::ConfirmSection(ConfirmReadings readings,
                               const core::IMonotonicClock& clock) noexcept
    : readings_(readings), clock_(clock)
{
}

// uses-cert: stamp GOLD 0932-A287-B200-2351
SectionName ConfirmSection::name() const
{
    return SectionName::fixed(kJsonConfirmField);
}

// uses-cert: stamp GOLD BA2B-DDC6-4E65-1357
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
    json.addText(kJsonConfirmFaultField,
                 confirmFaultName(readings_.progress.fault()));
    addTrialState(json, readings_, clock_.now());
    return sectionValueOrNone(json.str());
}

}  // namespace boot
