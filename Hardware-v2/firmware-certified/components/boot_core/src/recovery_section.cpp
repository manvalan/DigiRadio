// uses-cert: stamp-file GOLD 0948-0B12-F8E5-7F1B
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

// uses-cert: stamp GOLD C8C5-DA46-131D-BC24
RecoverySection::RecoverySection(const SafeReturnStatusCell& safeReturn)
    : safeReturn_(safeReturn)
{
}

// uses-cert: stamp GOLD FF36-E752-33F3-B1C8
std::string_view RecoverySection::name() const
{
    return kRecoverySectionName;
}

// uses-cert: stamp GOLD 4665-FDF1-D76C-8C00
std::optional<std::string> RecoverySection::renderValue() const
{
    JsonObjectBuilder json;
    json.addText(kRecoverySafeReturnField, safeReturnText(safeReturn_.get()));
    return json.str();
}

}  // namespace boot
