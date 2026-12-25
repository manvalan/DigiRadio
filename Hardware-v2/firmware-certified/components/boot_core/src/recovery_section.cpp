// uses-cert: stamp-file GOLD AED8-C91C-C028-606B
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

}  // namespace

// uses-cert: stamp GOLD 571B-4FC0-15AD-5BE2
RecoverySection::RecoverySection(const SafeReturnStatusCell& safeReturn,
                                 const BrownoutTally& brownouts,
                                 const core::IRestartPending& restart)
    : safeReturn_(safeReturn), brownouts_(brownouts), restart_(restart)
{
}

// uses-cert: stamp GOLD 2170-C5A5-6C6F-9DE0
SectionName RecoverySection::name() const
{
    return SectionName::fixed(kRecoverySectionName);
}

// uses-cert: stamp GOLD 3446-6BEB-D958-F1AE
std::optional<SectionValue> RecoverySection::renderValue() const
{
    JsonObjectBuilder json;
    json.addText(kRecoverySafeReturnField, safeReturnText(safeReturn_.get()));
    addBrownoutCount(json, brownouts_);
    addRestartPending(json, restart_);
    return sectionValueOrNone(json.str());
}

}  // namespace boot
