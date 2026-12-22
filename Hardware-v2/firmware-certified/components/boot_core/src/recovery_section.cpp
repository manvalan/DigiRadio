// uses-cert: stamp-file GOLD C946-F2AA-38E0-1B12
/// @file
/// JSON value of the "recovery" health section.

#include "boot/recovery_section.hpp"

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

}  // namespace

// uses-cert: stamp GOLD AA40-054C-52D4-7642
RecoverySection::RecoverySection(const SafeReturnStatusCell& safeReturn)
    : safeReturn_(safeReturn)
{
}

// uses-cert: stamp GOLD 0817-6C59-D177-5776
SectionName RecoverySection::name() const
{
    return SectionName::fixed(kRecoverySectionName);
}

// uses-cert: stamp GOLD 70FF-5434-5F28-D8D8
std::optional<SectionValue> RecoverySection::renderValue() const
{
    JsonObjectBuilder json;
    json.addText(kRecoverySafeReturnField, safeReturnText(safeReturn_.get()));
    return sectionValueOrNone(json.str());
}

}  // namespace boot
