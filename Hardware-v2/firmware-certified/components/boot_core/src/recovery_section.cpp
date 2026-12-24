// uses-cert: stamp-file GOLD 00EF-4D38-80D4-4EEA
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

}  // namespace

// uses-cert: stamp GOLD 9722-02DA-BD8D-0A1C
RecoverySection::RecoverySection(const SafeReturnStatusCell& safeReturn,
                                 const BrownoutTally& brownouts)
    : safeReturn_(safeReturn), brownouts_(brownouts)
{
}

// uses-cert: stamp GOLD 53E5-B2E4-00AD-F48B
RecoverySection::RecoverySection(const SafeReturnStatusCell& safeReturn,
                                 const BrownoutTally& brownouts,
                                 const InstallStatusCell& install)
    : safeReturn_(safeReturn), brownouts_(brownouts), install_(&install)
{
}

// uses-cert: stamp GOLD A6DA-F889-290D-6452
SectionName RecoverySection::name() const
{
    return SectionName::fixed(kRecoverySectionName);
}

// uses-cert: stamp GOLD 3BBD-90EE-9C1E-EA89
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
