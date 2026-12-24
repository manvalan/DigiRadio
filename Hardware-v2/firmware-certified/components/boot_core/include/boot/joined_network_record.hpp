// uses-cert: stamp-file GOLD 3021-D0FE-5A2D-BFC5
/// @file
/// The network the station was last told to join, and that it accepted.
#pragma once

#include <cstdint>
#include <optional>

#include "boot/wifi_credentials.hpp"

namespace boot {

/// Identifies a kept join: only equality means something.
enum class JoinGeneration : std::uint32_t {};

/// Whether the station held an address when a join was asked.
enum class LinkAtJoin : std::uint8_t { Down, Up };

/// Keeps the credentials of the last accepted join, so that what is proven
/// by the link is what was used, never what was saved since. No lock: the
/// boot (before the Wi-Fi task starts) and the Wi-Fi task are its only
/// callers.
// uses-cert: stamp GOLD 8445-32B7-C8FF-1B57
class JoinedNetworkRecord {
public:
    /// Records the credentials of an accepted join, as a new generation.
    /// A join asked while the link was up is not proven by that link.
    void keep(const WifiCredentials& credentials, LinkAtJoin link);

    /// The station holds no address: whatever comes next is a new link.
    void sawLinkDown() noexcept;

    /// True when a link held from now on was made by the kept join: it was
    /// asked with the link down, or the link was seen down since.
    [[nodiscard]] bool proven() const noexcept;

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
    bool proven_ = false;
};

}  // namespace boot
