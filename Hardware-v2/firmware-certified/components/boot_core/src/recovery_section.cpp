// uses-cert: stamp-file GOLD AF32-FAED-46A0-2855
/// @file
/// JSON value of the "recovery" health section.

#include "boot/recovery_section.hpp"

#include <cstdint>

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "boot/recovery_section_constants.hpp"

namespace boot {

namespace {

/// The text of the state of the return to the safe image.
// uses-cert: stamp GOLD 9500-3F15-0E63-F787
const char* safeReturnText(SafeReturnStatus status) noexcept
{
    switch (status) {
    case SafeReturnStatus::Failed:
        return kRecoverySafeReturnFailed;
    case SafeReturnStatus::MinimalMode:
        return kRecoverySafeReturnMinimal;
    case SafeReturnStatus::SafeMissing:
        return kRecoverySafeReturnMissing;
    case SafeReturnStatus::NotFailed:
        break;
    }
    return kRecoverySafeReturnOk;
}

/// Writes the brownouts counted, or null when the count is not known.
// uses-cert: stamp GOLD C975-2076-28EF-2FBB
void addBrownoutCount(JsonObjectBuilder& json, const BrownoutTally& tally)
{
    const std::optional<std::uint8_t> counted = tally.count();
    if (!counted.has_value()) {
        json.addLiteral(kRecoveryBrownoutCountField, kJsonNull);
        return;
    }
    json.addNumber(kRecoveryBrownoutCountField, *counted);
}

/// Writes where the installation is; "last" is null when nothing stopped.
// uses-cert: stamp GOLD B173-1A70-AFE8-6A32
void addInstall(JsonObjectBuilder& json, const InstallStatus& status)
{
    json.addText(kRecoveryStageField, nameOf(status.stage));
    if (status.last) {
        json.addText(kRecoveryLastField, *status.last);
    } else {
        json.addLiteral(kRecoveryLastField, kJsonNull);
    }
    json.addText(kRecoverySlotField, nameOf(status.slot));
}

/// Writes whether a restart is pending.
// uses-cert: stamp GOLD FECF-E805-263D-D16A
void addRestartPending(JsonObjectBuilder& json,
                       const core::IRestartPending& view)
{
    const bool pending = view.pending() == core::RestartPending::Yes;
    json.addLiteral(kRecoveryRestartPendingField,
                    pending ? kJsonTrue : kJsonFalse);
}

/// Writes why production last switched to the safe image.
// uses-cert: stamp GOLD B204-95FF-C066-E54E
void addLastSwitch(JsonObjectBuilder& json, const ISafeSwitchNote& note)
{
    const auto noted = note.read();
    if (!noted) {
        json.addText(kRecoveryLastSwitchField, kRecoveryUnknownSwitch);
        return;
    }
    if (!noted->has_value()) {
        json.addText(kRecoveryLastSwitchField, kRecoveryNoSwitch);
        return;
    }
    json.addText(kRecoveryLastSwitchField, safeSwitchReasonName(**noted));
}

}  // namespace

// uses-cert: stamp GOLD A769-6DFF-A233-8A06
RecoverySection::RecoverySection(const SafeReturnStatusCell& safeReturn,
                                 const BrownoutTally& brownouts,
                                 const core::IRestartPending& restart,
                                 const ISafeSwitchNote& lastSwitch)
    : safeReturn_(safeReturn),
      brownouts_(brownouts),
      restart_(restart),
      lastSwitch_(lastSwitch)
{
}

// uses-cert: stamp GOLD 25A7-9D32-6910-5CAF
RecoverySection::RecoverySection(const SafeReturnStatusCell& safeReturn,
                                 const BrownoutTally& brownouts,
                                 const core::IRestartPending& restart,
                                 SwitchAndInstall records)
    : safeReturn_(safeReturn),
      brownouts_(brownouts),
      restart_(restart),
      lastSwitch_(records.lastSwitch),
      install_(&records.install)
{
}

// uses-cert: stamp GOLD 7966-8663-473F-7B0C
SectionName RecoverySection::name() const
{
    return SectionName::fixed(kRecoverySectionName);
}

// uses-cert: stamp GOLD ABC4-7F86-2075-E225
std::optional<SectionValue> RecoverySection::renderValue() const
{
    JsonObjectBuilder json;
    json.addText(kRecoverySafeReturnField, safeReturnText(safeReturn_.get()));
    addBrownoutCount(json, brownouts_);
    addRestartPending(json, restart_);
    addLastSwitch(json, lastSwitch_);
    if (install_ != nullptr) {
        addInstall(json, install_->get());
    }
    return sectionValueOrNone(json.str());
}

}  // namespace boot
