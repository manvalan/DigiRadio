// uses-cert: stamp-file GOLD 8BB7-19D7-A78B-7DE8
/// @file
/// Proof that a call comes from a person's command.
#pragma once

#include <cstdint>

namespace platform {

/// Channel through which a person sent a command.
enum class CommandSource : std::uint8_t { Http, Ble };

class CommandAuthority;

/// The key to build an ExplicitCommand. Only CommandAuthority can make one,
/// so no other code can build the command token itself.
// uses-cert: stamp GOLD 1A33-FA85-C201-4784
class CommandPasskey {
private:
    friend class CommandAuthority;

    CommandPasskey() noexcept = default;
};

/// Token that calls which must never happen on their own ask for, such as
/// powering the analog domain. It proves that the call comes from a person's
/// command, never from boot or a timer. CommandAuthority hands it out.
// uses-cert: stamp GOLD 6033-26F1-449F-BDD6
class ExplicitCommand {
public:
    /// Builds the token for a command that arrived on the given channel.
    // uses-cert: stamp GOLD F2C3-F9A5-CC63-8752
    ExplicitCommand(CommandPasskey /*key*/, CommandSource source) noexcept
        : source_{source}
    {
    }

    /// Channel the command arrived on.
    // uses-cert: stamp GOLD C6A9-B7AB-2724-7A15
    [[nodiscard]] CommandSource source() const noexcept { return source_; }

private:
    CommandSource source_;
};

/// The single, audited entry point that creates command tokens. Only the
/// command layer may call it: the handlers of the HTTP and BLE commands in
/// components/commands. Search for "CommandAuthority" to review every use.
// uses-cert: stamp GOLD 2A79-E250-84F4-770B
class CommandAuthority {
public:
    /// Never built: it only offers the factory.
    CommandAuthority() = delete;

    /// The token for a command a person sent on the given channel.
    // uses-cert: stamp GOLD B73E-BBD2-AAFB-FBBE
    [[nodiscard]] static ExplicitCommand fromCommand(
        CommandSource source) noexcept
    {
        return ExplicitCommand{CommandPasskey{}, source};
    }
};

}  // namespace platform
