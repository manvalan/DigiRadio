// uses-cert: stamp-file GOLD 60A9-3B13-A96B-1BBB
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

/// Where the decision behind a command comes from.
enum class CommandSource : std::uint8_t {
    /// A person, over HTTP.
    Http,
    /// A person, over BLE.
    Ble,
    /// A preference the person stored before, applied after the boot.
    UserPreset,
    /// An alarm firing under that stored preference.
    Alarm,
    /// The low battery protection. It only ever switches off.
    BatteryGuard,
    /// The switch-off on battery with nobody listening. It only ever
    /// switches off.
    IdleGuard,
};

/// True when a person is sending the command now. Calls that change stored
/// data or the preference itself accept no other source.
// uses-cert: stamp GOLD 83EA-405B-4DC5-F555
[[nodiscard]] constexpr bool isPersonCommand(CommandSource source) noexcept
{
    return source == CommandSource::Http || source == CommandSource::Ble;
}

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
/// powering the analog domain. It proves that the call comes from a person:
/// a command sent now, or a preference stored before and applied after the
/// boot (see CommandSource). Never the boot itself. CommandAuthority hands it
/// out.
// uses-cert: stamp GOLD CA95-E024-2EB2-F005
class ExplicitCommand {
public:
    /// Builds the token for a command from the given source.
    // uses-cert: stamp GOLD F2C3-F9A5-CC63-8752
    ExplicitCommand(CommandPasskey /*key*/, CommandSource source) noexcept
        : source_{source}
    {
    }

    /// Source of the command.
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
/// dispatcher of the commands in components/commands. The
/// ctest command_authority_callers lists any other caller as a failure.
// uses-cert: stamp GOLD 8992-2F38-B7AD-BECB
class CommandAuthority {
public:
    /// Never built: it only offers the factory.
    CommandAuthority() = delete;

    /// The token for a command from the given source.
    // uses-cert: stamp GOLD DA98-D71E-4374-B995
    [[nodiscard]] static ExplicitCommand fromCommand(
        CommandLayerKey /*key*/, CommandSource source) noexcept
    {
        return ExplicitCommand{CommandPasskey{}, source};
    }
};

}  // namespace platform
