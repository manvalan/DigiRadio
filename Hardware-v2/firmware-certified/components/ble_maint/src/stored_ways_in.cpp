// uses-cert: stamp-file GOLD 6B2C-78AD-4C3B-E3F0
/// @file
/// Reads the two records and says whether either gives a way in.

#include "ble_maint/stored_ways_in.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD F4CE-FD71-A364-FA69
StoredWaysIn::StoredWaysIn(const IPasswordStore& records,
                           const boot::IBoardApSecret& secret) noexcept
    : records_(records), secret_(secret)
{
}

// uses-cert: stamp GOLD 0CB5-2597-C152-1CB5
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
