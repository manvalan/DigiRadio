// uses-cert: stamp-file GOLD BF60-2A4B-9C8E-22F3
/// @file
/// Current-password check by salted hash.

#include "ble_maint/hash_password_check.hpp"

#include <algorithm>

#include "ble_maint/constant_time.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD D8D0-AEBA-7AF6-9B15
HashPasswordCheck::HashPasswordCheck(const IPasswordHasher& hasher) noexcept
    : hasher_(hasher)
{
}

/// The derived hash is erased as soon as it has been compared.
// uses-cert: stamp GOLD CC6E-EAC7-417B-61CB
PasswordMatch HashPasswordCheck::matches(const MaintenancePassword& password,
                                         const PasswordRecord& record) const
{
    auto derived = hasher_.derive(password, record.hash().salt);
    if (!derived) {
        return PasswordMatch::Mismatch;
    }
    const bool equal = constantTimeEqual(*derived, record.hash().hash);
    std::fill(derived->begin(), derived->end(), 0);
    return equal ? PasswordMatch::Match : PasswordMatch::Mismatch;
}

}  // namespace ble_maint
