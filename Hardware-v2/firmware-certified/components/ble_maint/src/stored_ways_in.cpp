// uses-cert: stamp-file GOLD 8558-D56E-EDC7-2795
/// @file
/// Reads the two records and says whether either gives a way in.

#include "ble_maint/stored_ways_in.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 6E77-B7AF-8E32-69B9
StoredWaysIn::StoredWaysIn(const IPasswordStore& records,
                           const boot::IBoardApSecret& secret) noexcept
    : records_(records), secret_(secret)
{
}

// uses-cert: stamp GOLD 16A4-4FF9-233B-348A
boot::WaysIn StoredWaysIn::look() const
{
    const auto record = records_.load();
    const bool noPassword = record ? !record->has_value()
                                   : record.error() != StoreError::ReadFailed;
    const auto secret = secret_.read();
    const bool noSecret =
        !secret &&
        secret.error() != boot::ApSecretError::StoreUnavailable;
    return noPassword && noSecret ? boot::WaysIn::None : boot::WaysIn::Some;
}

}  // namespace ble_maint
