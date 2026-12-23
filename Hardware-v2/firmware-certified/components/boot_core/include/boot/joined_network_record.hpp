// uses-cert: stamp-file GOLD C245-6C46-A6EA-E12E
/// @file
/// The network the station was last told to join, and that it accepted.
#pragma once

#include <cstdint>
#include <optional>

#include "boot/wifi_credentials.hpp"

namespace boot {

/// Identifies a kept join: only equality means something.
enum class JoinGeneration : std::uint32_t {};

/// Keeps the credentials of the last accepted join, so that what is proven
/// by the link is what was used, never what was saved since. No lock: the
/// boot (before the Wi-Fi task starts) and the Wi-Fi task are its only
/// callers.
// uses-cert: stamp GOLD 2ADC-67B0-6AAC-50EF
class JoinedNetworkRecord {
public:
    /// Records the credentials of an accepted join, as a new generation.
    void keep(const WifiCredentials& credentials);

    /// Forgets them: the station no longer stands for any network.
    void forget() noexcept;

    /// The credentials, or none since the last forget.
    [[nodiscard]] const std::optional<WifiCredentials>& credentials()
        const noexcept;

    /// The number of the last keep.
    [[nodiscard]] JoinGeneration generation() const noexcept;

private:
    std::optional<WifiCredentials> credentials_;
    std::uint32_t generation_ = 0;
};

}  // namespace boot
