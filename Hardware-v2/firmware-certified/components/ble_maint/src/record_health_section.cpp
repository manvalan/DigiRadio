// uses-cert: stamp-file GOLD 026A-D931-278F-8323
/// @file
/// Health member of the password record.

#include "ble_maint/record_health_section.hpp"

#include "ble_maint/ble_constants.hpp"
#include "boot/json_constants.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 706E-8744-C154-4BB1
void RecordHealthSection::note(
    const std::expected<std::optional<PasswordRecord>, StoreError>&
        loaded) noexcept
{
    if (!loaded && loaded.error() == StoreError::ReadFailed) {
        return;
    }
    newer_ = !loaded && loaded.error() == StoreError::NewerVersion;
}

// uses-cert: stamp GOLD 9FFE-A3EF-C712-F939
std::string_view RecordHealthSection::name() const { return kRecordHealthName; }

// uses-cert: stamp GOLD F5C1-9B0E-F9BD-8648
std::optional<std::string> RecordHealthSection::renderValue() const
{
    return std::string(newer_ ? kRecordHealthNewer : boot::kJsonNull);
}

}  // namespace ble_maint
