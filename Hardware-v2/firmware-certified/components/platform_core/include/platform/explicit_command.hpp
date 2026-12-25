// uses-cert: stamp-file GOLD 4CB9-E66C-285E-CA86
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
    /// A person, on the BOOT button of the board.
    Button,
};

/// True when a person is sending the command now. Calls that change stored
/// data or the preference itself accept no other source.
// uses-cert: stamp GOLD 78F5-46ED-A784-0E1D
[[nodiscard]] constexpr bool isPersonCommand(CommandSource source) noexcept
{
    return source == CommandSource::Http || source == CommandSource::Ble
        || source == CommandSource::Button;
}

class CommandAuthority;

/// The key to build an ExplicitCommand. Only CommandAuthority can make one,
/// so no other code can build the command token itself.
// uses-cert: stamp GOLD 9C2B-8BE4-288B-25DE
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
// uses-cert: stamp GOLD 8F30-BBF2-2947-6CEE
class ExplicitCommand {
public:
    /// Builds the token for a command from the given source.
    // uses-cert: stamp GOLD EB49-11D0-8BB9-BA30
    ExplicitCommand(CommandPasskey /*key*/, CommandSource source) noexcept
        : source_{source}
    {
    }

    /// Source of the command.
    // uses-cert: stamp GOLD C5FD-DCDB-FAE7-402C
    [[nodiscard]] CommandSource source() const noexcept { return source_; }

private:
    CommandSource source_;
};

/// The key to ask CommandAuthority for a token. Only the dispatcher of the
/// command layer can make one, plus the stand-in of the host tests, which
/// no firmware source defines.
// uses-cert: stamp GOLD 476D-D8F6-E070-D536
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
// uses-cert: stamp GOLD 2CB4-1432-8ECA-99B8
class CommandAuthority {
public:
    /// Never built: it only offers the factory.
    CommandAuthority() = delete;

    /// The token for a command from the given source.
    // uses-cert: stamp GOLD 4CF6-15C4-85D6-90DC
    [[nodiscard]] static ExplicitCommand fromCommand(
        CommandLayerKey /*key*/, CommandSource source) noexcept
    {
        return ExplicitCommand{CommandPasskey{}, source};
    }
};

}  // namespace platform
