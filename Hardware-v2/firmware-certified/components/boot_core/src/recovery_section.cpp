// uses-cert: stamp-file GOLD 61A1-4849-987E-8C21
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
// uses-cert: stamp GOLD 85EE-ADAC-D7D1-D8C4
const char* safeReturnText(SafeReturnStatus status) noexcept
{
    switch (status) {
    case SafeReturnStatus::Failed:
        return kRecoverySafeReturnFailed;
    case SafeReturnStatus::MinimalMode:
        return kRecoverySafeReturnMinimal;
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

// uses-cert: stamp GOLD A8CA-E890-907C-1402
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

// uses-cert: stamp GOLD 49A2-5821-2DF9-2DA7
SectionName RecoverySection::name() const
{
    return SectionName::fixed(kRecoverySectionName);
}

// uses-cert: stamp GOLD 2DFC-BE97-9596-C5A0
std::optional<SectionValue> RecoverySection::renderValue() const
{
    JsonObjectBuilder json;
    json.addText(kRecoverySafeReturnField, safeReturnText(safeReturn_.get()));
    addBrownoutCount(json, brownouts_);
    addRestartPending(json, restart_);
    addLastSwitch(json, lastSwitch_);
    return sectionValueOrNone(json.str());
}

}  // namespace boot
