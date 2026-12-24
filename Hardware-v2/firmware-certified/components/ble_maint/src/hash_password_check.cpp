// uses-cert: stamp-file GOLD E76C-C4A2-1BE1-1133
/// @file
/// Current-password check by salted hash.

#include "ble_maint/hash_password_check.hpp"

#include <algorithm>

#include "ble_maint/constant_time.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 1CF5-F436-6E0C-909B
HashPasswordCheck::HashPasswordCheck(const IPasswordHasher& hasher) noexcept
    : hasher_(hasher)
{
}

/// The derived hash is erased as soon as it has been compared.
// uses-cert: stamp GOLD 852A-3A34-476C-8714
PasswordMatch HashPasswordCheck::matches(const MaintenancePassword& password,
                                         const PasswordRecord& record) const
{
    auto derived = hasher_.derive(password, record.hash().salt,
                                  record.hash().iterations);
    if (!derived) {
        return PasswordMatch::Mismatch;
    }
    const bool equal = constantTimeEqual(*derived, record.hash().hash);
    std::fill(derived->begin(), derived->end(), 0);
    return equal ? PasswordMatch::Match : PasswordMatch::Mismatch;
}

}  // namespace ble_maint
