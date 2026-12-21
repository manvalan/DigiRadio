// uses-cert: stamp-file GOLD 2936-E7DD-AB44-F343
/// @file
/// Proof that a call comes from a person's command.
#pragma once

#include <cstdint>

namespace commands {
class CommandDispatcher;
}  // namespace commands

namespace platform_test {
/// Stand-in for the dispatcher, defined only in the host tests.
struct CommandKeyForTests;
}  // namespace platform_test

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

/// The key to ask CommandAuthority for a token. Only the dispatcher of the
/// command layer can make one, plus the stand-in of the host tests, which
/// no firmware source defines.
// uses-cert: stamp GOLD EFF5-5964-8720-0060
class CommandLayerKey {
private:
    friend class commands::CommandDispatcher;
    friend struct platform_test::CommandKeyForTests;

    CommandLayerKey() noexcept = default;
};

/// The single, audited entry point that creates command tokens. Only the
/// command layer can call it, because it alone can make the key: the
/// dispatcher of the HTTP and BLE commands in components/commands. The
/// ctest command_authority_callers lists any other caller as a failure.
// uses-cert: stamp GOLD 98C5-5668-E287-B5DC
class CommandAuthority {
public:
    /// Never built: it only offers the factory.
    CommandAuthority() = delete;

    /// The token for a command a person sent on the given channel.
    // uses-cert: stamp GOLD DA98-D71E-4374-B995
    [[nodiscard]] static ExplicitCommand fromCommand(
        CommandLayerKey /*key*/, CommandSource source) noexcept
    {
        return ExplicitCommand{CommandPasskey{}, source};
    }
};

}  // namespace platform
