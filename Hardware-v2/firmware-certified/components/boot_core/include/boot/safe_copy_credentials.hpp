// uses-cert: stamp-file GOLD 02C7-3B99-7732-2E78
/// @file
/// Credentials the safe image can read whole, the only ones that are copied.
#pragma once

#include <expected>
#include <string_view>

#include "boot/mirror_outcome.hpp"
#include "boot/wifi_credentials.hpp"

namespace boot {

/// A network within the limits of the safe image: a name of one to
/// kSafeImageSsidMaxBytes bytes, and no password or one of the WPA2 lengths
/// up to kSafeImagePassMaxBytes, neither with a NUL byte.
// uses-cert: stamp GOLD 5FD1-36C3-0B02-4F18
class SafeCopyCredentials {
public:
    /// The network, or TooLong when the safe image could not take it. Pure.
    [[nodiscard]] static std::expected<SafeCopyCredentials, MirrorOutcome>
    make(std::string_view ssid, std::string_view password);

    /// The network name and the password.
    [[nodiscard]] const WifiCredentials& network() const noexcept;

private:
    /// Only make() builds a value.
    explicit SafeCopyCredentials(WifiCredentials network) noexcept;

    WifiCredentials network_;
};

/// True when both have the same name and the same password.
[[nodiscard]] bool sameNetwork(const WifiCredentials& left,
                               const WifiCredentials& right) noexcept;

}  // namespace boot
