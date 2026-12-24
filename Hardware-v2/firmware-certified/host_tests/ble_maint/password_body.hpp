// uses-cert: stamp-file GOLD 67E3-17BC-AFB8-5D62
/// @file
/// Builders of the request bodies of the password endpoint, shared by the
/// tests of the request and of the endpoint.
#pragma once

#include <string>
#include <string_view>

namespace ble_maint_test {

/// A body with only the new password.
// uses-cert: stamp GOLD A14F-E9F0-F6D8-7CFC
inline std::string newOnlyBody(std::string_view password)
{
    return "{\"password\":\"" + std::string(password) + "\"}";
}

/// A body with the new and the current password.
// uses-cert: stamp GOLD 0974-143A-5690-32C5
inline std::string bothBody(std::string_view password,
                            std::string_view current)
{
    return "{\"password\":\"" + std::string(password) + "\",\"current\":\"" +
           std::string(current) + "\"}";
}

}  // namespace ble_maint_test
