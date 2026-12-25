// uses-cert: stamp-file GOLD 16D1-316D-55E6-2460
/// @file
/// Why the last join failed.
#pragma once

#include <atomic>
#include <cstdint>

#include "boot/wifi_credentials.hpp"

namespace boot {

/// The kind of failure of a join.
enum class JoinFailureCause : std::uint8_t {
    /// None reported.
    None,
    /// The network refused the password.
    Authentication,
    /// The network was not found.
    NoNetwork,
    /// Any other end of a link.
    Other
};

/// A join that failed.
// uses-cert: stamp GOLD D9D3-70C5-7305-273B
struct JoinFailure {
    /// The network and password that were tried.
    WifiCredentials network;
    /// Why it failed.
    JoinFailureCause cause;
};

/// The kind of a reason code of the driver.
[[nodiscard]] JoinFailureCause causeOf(std::uint8_t reason) noexcept;

/// Keeps why the join in course failed, from the event task of the driver to
/// the Wi-Fi task. A refused password is not overwritten by a later end.
// uses-cert: stamp GOLD 4617-C03E-E440-086A
class JoinFailureLatch {
public:
    /// Takes the reason of an end of the link.
    void note(std::uint8_t reason) noexcept;

    /// A new join starts: forgets.
    void clear() noexcept;

    /// What happened since the last clear.
    [[nodiscard]] JoinFailureCause cause() const noexcept;

private:
    std::atomic<JoinFailureCause> cause_{JoinFailureCause::None};
};

}  // namespace boot
