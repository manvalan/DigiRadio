// uses-cert: stamp-file GOLD 91D7-D44A-F007-592A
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
// uses-cert: stamp GOLD 98F6-59E4-31B3-B390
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
// uses-cert: stamp GOLD 5088-A989-B86E-AE4D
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
// uses-cert: stamp GOLD B2F8-6C65-56E9-6E8F
void addRestartPending(JsonObjectBuilder& json, const IRestartPending& view)
{
    const bool pending = view.pending() == RestartPending::Yes;
    json.addLiteral(kRecoveryRestartPendingField,
                    pending ? kJsonTrue : kJsonFalse);
}

}  // namespace

// uses-cert: stamp GOLD 8B43-0CD1-241E-48D7
RecoverySection::RecoverySection(const SafeReturnStatusCell& safeReturn,
                                 const BrownoutTally& brownouts,
                                 const IRestartPending& restart)
    : safeReturn_(safeReturn), brownouts_(brownouts), restart_(restart)
{
}

// uses-cert: stamp GOLD A368-8BAB-B7D4-12A8
SectionName RecoverySection::name() const
{
    return SectionName::fixed(kRecoverySectionName);
}

// uses-cert: stamp GOLD 66EC-8EF5-32F6-B4BB
std::optional<SectionValue> RecoverySection::renderValue() const
{
    JsonObjectBuilder json;
    json.addText(kRecoverySafeReturnField, safeReturnText(safeReturn_.get()));
    addBrownoutCount(json, brownouts_);
    addRestartPending(json, restart_);
    return sectionValueOrNone(json.str());
}

}  // namespace boot
