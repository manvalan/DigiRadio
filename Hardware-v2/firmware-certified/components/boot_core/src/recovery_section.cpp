// uses-cert: stamp-file GOLD B185-59B6-3145-615E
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

}  // namespace

// uses-cert: stamp GOLD 16E7-A91C-8004-39F2
RecoverySection::RecoverySection(const SafeReturnStatusCell& safeReturn,
                                 const BrownoutTally& brownouts)
    : safeReturn_(safeReturn), brownouts_(brownouts)
{
}

// uses-cert: stamp GOLD 24D4-336A-A64B-13AE
SectionName RecoverySection::name() const
{
    return SectionName::fixed(kRecoverySectionName);
}

// uses-cert: stamp GOLD A85B-3A24-1D50-5009
std::optional<SectionValue> RecoverySection::renderValue() const
{
    JsonObjectBuilder json;
    json.addText(kRecoverySafeReturnField, safeReturnText(safeReturn_.get()));
    addBrownoutCount(json, brownouts_);
    return sectionValueOrNone(json.str());
}

}  // namespace boot
