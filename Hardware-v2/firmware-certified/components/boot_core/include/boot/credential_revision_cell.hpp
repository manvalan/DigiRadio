// uses-cert: stamp-file GOLD EEB2-8636-696D-E4C7
/// @file
/// Number of the last save of the Wi-Fi credentials, shared between tasks.
#pragma once

#include <atomic>
#include <cstdint>

namespace boot {

/// Identifies a save of the credentials: only equality means something.
enum class CredentialRevision : std::uint32_t {};

/// Tells the Wi-Fi task that another task has saved new credentials.
// uses-cert: stamp GOLD A41A-D960-FDA8-8D97
class CredentialRevisionCell {
public:
    /// Records that new credentials have been saved.
    void advance() noexcept;

    /// The revision of the last save.
    [[nodiscard]] CredentialRevision current() const noexcept;

private:
    std::atomic<std::uint32_t> revision_{0};
};

}  // namespace boot
