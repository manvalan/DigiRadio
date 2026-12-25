// uses-cert: stamp-file GOLD E347-9E9C-F1D2-9878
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

// uses-cert: stamp GOLD 4274-60A0-FC1F-A271
RecoverySection::RecoverySection(const SafeReturnStatusCell& safeReturn,
                                 const BrownoutTally& brownouts,
                                 const core::IRestartPending& restart)
    : safeReturn_(safeReturn), brownouts_(brownouts), restart_(restart)
{
}

// uses-cert: stamp GOLD 0444-5886-AE98-D23D
RecoverySection::RecoverySection(const SafeReturnStatusCell& safeReturn,
                                 const BrownoutTally& brownouts,
                                 const core::IRestartPending& restart,
                                 const InstallStatusCell& install)
    : safeReturn_(safeReturn), brownouts_(brownouts), restart_(restart),
      install_(&install)
{
}

// uses-cert: stamp GOLD B503-23FA-7FA0-251D
SectionName RecoverySection::name() const
{
    return SectionName::fixed(kRecoverySectionName);
}

// uses-cert: stamp GOLD FD23-36BE-B8B2-611A
std::optional<SectionValue> RecoverySection::renderValue() const
{
    JsonObjectBuilder json;
    json.addText(kRecoverySafeReturnField, safeReturnText(safeReturn_.get()));
    addBrownoutCount(json, brownouts_);
    addRestartPending(json, restart_);
    if (install_ != nullptr) {
        addInstall(json, install_->get());
    }
    return sectionValueOrNone(json.str());
}

}  // namespace boot
