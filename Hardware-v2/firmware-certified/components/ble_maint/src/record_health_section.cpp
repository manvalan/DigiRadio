// uses-cert: stamp-file GOLD 4847-E58C-3437-1C81
/// @file
/// Health member of the password record.

#include "ble_maint/record_health_section.hpp"

#include "ble_maint/ble_constants.hpp"
#include "boot/json_constants.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 58BA-6EF3-90EB-FE9C
void RecordHealthSection::note(
    const std::expected<std::optional<PasswordRecord>, StoreError>&
        loaded) noexcept
{
    if (!loaded && loaded.error() == StoreError::ReadFailed) {
        return;
    }
    newer_ = !loaded && loaded.error() == StoreError::NewerVersion;
}

// uses-cert: stamp GOLD 5672-2650-2E99-6167
boot::SectionName RecordHealthSection::name() const
{
    return boot::SectionName::fixed(kRecordHealthName);
}

// uses-cert: stamp GOLD 6E5D-0E56-B4BC-A0FA
std::optional<boot::SectionValue> RecordHealthSection::renderValue() const
{
    return boot::sectionValueOrNone(
        std::string(newer_ ? kRecordHealthNewer : boot::kJsonNull));
}

}  // namespace ble_maint
