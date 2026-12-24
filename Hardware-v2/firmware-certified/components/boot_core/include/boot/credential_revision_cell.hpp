// uses-cert: stamp-file GOLD 99DB-5CFA-0A92-1A70
/// @file
/// Number of the last save of the Wi-Fi credentials, shared between tasks.
#pragma once

#include <atomic>
#include <cstdint>

namespace boot {

/// Identifies a save of the credentials: only equality means something.
enum class CredentialRevision : std::uint32_t {};

/// Tells the Wi-Fi task that another task has saved new credentials.
// uses-cert: stamp GOLD 4570-0F88-F54E-98F2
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
