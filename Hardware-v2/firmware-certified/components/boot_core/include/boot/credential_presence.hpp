// uses-cert: stamp-file GOLD 2C2F-A84B-EB56-24F6
/// @file
/// Whether the boot found Wi-Fi credentials, shared between the start that
/// reads them and the health card that shows it.
#pragma once

#include <atomic>
#include <cstdint>

namespace boot {

/// What the read of the stored Wi-Fi credentials gave.
enum class CredentialPresence : std::uint8_t {
    /// Credentials were read, or were not looked for yet.
    Present,
    /// No credentials, or none that can be read.
    Missing,
};

/// The presence, written by the main task and read by the HTTP and confirm
/// tasks.
// uses-cert: stamp GOLD 8962-E39B-BD17-B8D5
class CredentialPresenceCell {
public:
    /// Starts at Present: nothing is missing before the read.
    CredentialPresenceCell() noexcept = default;

    /// Publishes what the read gave.
    void set(CredentialPresence presence) noexcept;

    /// The presence last published.
    [[nodiscard]] CredentialPresence get() const noexcept;

private:
    std::atomic<CredentialPresence> presence_{CredentialPresence::Present};
};

}  // namespace boot
