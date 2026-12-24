// uses-cert: stamp-file GOLD 2CB5-95CC-F211-1357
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

/// Writes where the installation is; "last" is null when nothing stopped.
// uses-cert: stamp GOLD 954C-C06E-3287-DA6F
void addInstall(JsonObjectBuilder& json, const InstallStatus& status)
{
    json.addText(kRecoveryStageField, status.stage);
    if (status.last) {
        json.addText(kRecoveryLastField, *status.last);
    } else {
        json.addLiteral(kRecoveryLastField, kJsonNull);
    }
    json.addText(kRecoverySlotField, status.slot);
}

}  // namespace

// uses-cert: stamp GOLD 09BD-E3A9-0AF6-77B0
RecoverySection::RecoverySection(const SafeReturnStatusCell& safeReturn,
                                 const BrownoutTally& brownouts)
    : safeReturn_(safeReturn), brownouts_(brownouts)
{
}

// uses-cert: stamp GOLD D95E-845E-EA89-FE1B
RecoverySection::RecoverySection(const SafeReturnStatusCell& safeReturn,
                                 const BrownoutTally& brownouts,
                                 const InstallStatusCell& install)
    : safeReturn_(safeReturn), brownouts_(brownouts), install_(&install)
{
}

// uses-cert: stamp GOLD CD2B-1092-4D11-753D
SectionName RecoverySection::name() const
{
    return SectionName::fixed(kRecoverySectionName);
}

// uses-cert: stamp GOLD CA7C-A1AD-948B-7A56
std::optional<SectionValue> RecoverySection::renderValue() const
{
    JsonObjectBuilder json;
    json.addText(kRecoverySafeReturnField, safeReturnText(safeReturn_.get()));
    addBrownoutCount(json, brownouts_);
    if (install_ != nullptr) {
        addInstall(json, install_->get());
    }
    return sectionValueOrNone(json.str());
}

}  // namespace boot
