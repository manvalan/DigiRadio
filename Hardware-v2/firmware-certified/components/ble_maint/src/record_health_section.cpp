// uses-cert: stamp-file GOLD D005-A7FA-CC7D-792E
/// @file
/// Health member of the password record.

#include "ble_maint/record_health_section.hpp"

#include "ble_maint/ble_constants.hpp"
#include "boot/json_constants.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD EA41-D3C6-DD1C-6F79
void RecordHealthSection::note(
    const std::expected<std::optional<PasswordRecord>, StoreError>&
        loaded) noexcept
{
    if (!loaded && loaded.error() == StoreError::ReadFailed) {
        return;
    }
    newer_ = !loaded && loaded.error() == StoreError::NewerVersion;
}

// uses-cert: stamp GOLD E26A-9FF2-F585-D3B8
boot::SectionName RecordHealthSection::name() const
{
    return boot::SectionName::fixed(kRecordHealthName);
}

// uses-cert: stamp GOLD E398-1C3C-6EC7-2E4A
std::optional<boot::SectionValue> RecordHealthSection::renderValue() const
{
    return boot::sectionValueOrNone(
        std::string(newer_ ? kRecordHealthNewer : boot::kJsonNull));
}

}  // namespace ble_maint
