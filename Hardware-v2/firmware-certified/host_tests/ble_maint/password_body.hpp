// uses-cert: stamp-file GOLD 9DE0-295E-A9E7-CC57
/// @file
/// Builders of the request bodies of the password endpoint, shared by the
/// tests of the request and of the endpoint.
#pragma once

#include <string>
#include <string_view>

namespace ble_maint_test {

/// A body with only the new password.
// uses-cert: stamp GOLD EE0A-C7E0-3429-7731
inline std::string newOnlyBody(std::string_view password)
{
    return "{\"password\":\"" + std::string(password) + "\"}";
}

/// A body with the new and the current password.
// uses-cert: stamp GOLD 2933-628D-9CCE-AD4E
inline std::string bothBody(std::string_view password,
                            std::string_view current)
{
    return "{\"password\":\"" + std::string(password) + "\",\"current\":\"" +
           std::string(current) + "\"}";
}

}  // namespace ble_maint_test
