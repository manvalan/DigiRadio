// uses-cert: stamp-file GOLD 4237-0C53-4FBC-DDF0
/// @file
/// Proof that a call comes from a person's command.
#pragma once

#include <cstdint>

namespace platform {

/// Channel through which a person sent a command.
enum class CommandSource : std::uint8_t { Http, Ble };

/// Token that calls which must never happen on their own ask for, such as
/// powering the analog domain. Only command handlers create it: it proves
/// that the call comes from a person's command, never from boot or a timer.
// uses-cert: stamp GOLD 0C18-E57F-DF8B-4B13
class ExplicitCommand {
public:
    /// Builds the token for a command that arrived on the given channel.
    // uses-cert: stamp GOLD ECE3-0D91-0D7A-800C
    explicit ExplicitCommand(CommandSource source) noexcept
        : source_{source}
    {
    }

    /// Channel the command arrived on.
    // uses-cert: stamp GOLD C6A9-B7AB-2724-7A15
    [[nodiscard]] CommandSource source() const noexcept { return source_; }

private:
    CommandSource source_;
};

}  // namespace platform
