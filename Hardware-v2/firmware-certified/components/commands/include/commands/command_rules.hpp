// uses-cert: stamp-file GOLD 381A-1967-B74B-C5A5
/// @file
/// Command registry: which command may arrive over which channel.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "commands/command_constants.hpp"

namespace commands {

/// Every command the device answers to, in the order of the rule table.
enum class CommandId : std::uint8_t {
    /// Reports the state of the device. Read-only.
    Status,
    /// Reports the diagnostics of the device. Read-only.
    Diag,
    /// Stores new Wi-Fi credentials.
    WifiSet,
    /// Restarts the device on the safe image.
    SafeRestart,
    /// Writes an update image to a slot.
    Ota,
    /// Confirms the image that is running.
    ConfirmImage,
    /// Writes a slot of the flash.
    WriteSlot,
    /// Erases the non-volatile storage.
    EraseNvs,
    /// Writes the EEPROM.
    WriteEeprom,
    /// Writes the external flash.
    WriteExternalFlash,
    /// Reports what the radio is playing. Read-only.
    RadioRead,
    /// Tunes, plays or stops the radio.
    RadioControl,
    /// Reports the stored stations. Read-only.
    StationsRead,
    /// Changes the stored stations.
    StationsWrite,
    /// Reports the audio settings. Read-only.
    AudioRead,
    /// Changes the audio settings.
    AudioWrite,
    /// Powers the analog domain on.
    AnalogOn,
    /// Powers the analog domain off.
    AnalogOff,
    /// Stores that the analog domain may power on by itself after boot.
    AnalogAutoOn,
    /// Stores that only a command powers the analog domain on.
    AnalogAutoOff,
    /// Stores whether a battery is fitted.
    BatteryFittedSet,
    /// Reads and compares the self boot EEPROM of the DSP; it writes nothing
    /// there, but the audio stops while it runs.
    DspEepromRead,
    /// Stores an option of the board; it applies from the next boot.
    BoardOptionWrite,
    /// Writes the self boot EEPROM of the DSP.
    DspEepromWrite,
    /// Opens the DSP bridge to parameters: reads, and writes of data memory.
    BridgeOpen,
    /// Opens the DSP bridge to the whole program, registers included.
    BridgeOpenProgram,
    /// Closes the DSP bridge.
    BridgeClose,
    /// Reports the network and the networks seen. Read-only.
    NetworkRead,
    /// Forgets the stored Wi-Fi credentials.
    WifiForget,
    /// Reports the state of the system, such as standby. Read-only.
    SystemRead,
    /// Puts the device in standby or wakes it.
    PowerControl,
    /// Reports the timers. Read-only.
    TimerRead,
    /// Changes the timers.
    TimerWrite,
    /// Measures and stores the radio calibration.
    RadioCalibrate,
    /// Reports the DSP levels and parameters. Read-only.
    DspRead,
    /// Changes DSP parameters and functions.
    DspWrite,
    /// Reports the Bluetooth module and its devices. Read-only.
    BluetoothRead,
    /// Drives the Bluetooth module and its saved settings.
    BluetoothControl,
    /// Reports the clock of the device. Read-only.
    ClockRead,
    /// Gives the clock the time of the app.
    ClockWrite,
    /// Gives the consent to confirm the running image; confirms nothing.
    GrantConfirmConsent,
    /// Reports the state of the Bluetooth module. Read-only.
    BtStatus,
    /// Opens the Bluetooth pairing window.
    BtPair,
    /// Formats the missing filesystem of U3; every file of it is lost.
    FsFormat,
};

/// The channels a command can arrive over.
enum class Channel : std::uint8_t {
    /// The HTTP interface, which admits every command.
    Http,
    /// The BLE maintenance interface, which admits a few commands only.
    Ble,
    /// The BOOT button of the board, pressed by a person in front of it. It
    /// only switches the radio on and off.
    Button,
};

/// Answer of the registry: the command is either run or refused.
enum class Verdict : std::uint8_t {
    /// The command may run on this channel.
    Allowed,
    /// The command is refused on this channel.
    Denied,
};

/// What a command changes, documented per command in the rule table.
enum class SideEffect : std::uint8_t {
    /// Changes nothing.
    ReadOnly,
    /// Changes the stored configuration.
    ConfigWrite,
    /// Restarts the device.
    Reboot,
    /// Writes an image into a slot.
    ImageWrite,
    /// Marks the running image as good.
    ImageConfirm,
    /// Erases stored data.
    Erase,
    /// Writes a memory chip.
    MemoryWrite,
    /// Changes what plays or how loud; never power, OTA, confirmation or
    /// memories.
    AudioControl,
    /// Switches the power of the analog domain.
    AnalogPower,
    /// Opens or closes the bridge that lets a PC read and write the DSP.
    DspDebug,
    /// Makes the Bluetooth module visible for a limited time.
    RadioVisibility,
};

/// The set of channels that admit a command.
// uses-cert: stamp GOLD FA65-2B67-D497-7D81
class ChannelMask {
public:
    /// The set that holds this channel only.
    // uses-cert: stamp GOLD 74F9-8FA5-FBB1-B14A
    constexpr explicit ChannelMask(Channel channel) noexcept
        : bits_(bitOf(channel))
    {
    }

    /// The same set with one more channel.
    // uses-cert: stamp GOLD 2742-24D1-95D2-099B
    [[nodiscard]] constexpr ChannelMask with(Channel channel) const noexcept
    {
        ChannelMask wider{*this};
        wider.bits_ |= bitOf(channel);
        return wider;
    }

    /// True when the set holds the channel.
    // uses-cert: stamp GOLD BF40-D274-E269-5C5A
    [[nodiscard]] constexpr bool contains(Channel channel) const noexcept
    {
        return (bits_ & bitOf(channel)) != 0;
    }

private:
    /// Bit of one channel.
    // uses-cert: stamp GOLD FE93-2FE7-BD77-12A9
    [[nodiscard]] static constexpr std::uint8_t bitOf(
        Channel channel) noexcept
    {
        return static_cast<std::uint8_t>(
            1U << static_cast<std::uint8_t>(channel));
    }

    std::uint8_t bits_;
};

/// The two network channels: HTTP and BLE.
constexpr ChannelMask kBothChannels =
    ChannelMask{Channel::Http}.with(Channel::Ble);

/// The switch-on: a person over HTTP or at the button.
constexpr ChannelMask kHttpAndButton =
    ChannelMask{Channel::Http}.with(Channel::Button);

/// The switch-off: a person over any channel.
constexpr ChannelMask kEveryChannel = kBothChannels.with(Channel::Button);

/// Mask of the channel that admits the command over HTTP only.
constexpr ChannelMask kHttpOnly{Channel::Http};

/// One row of the rule table: a command and the channels that admit it.
// uses-cert: stamp GOLD CF3D-45F0-E6C9-E0F6
struct CommandRule {
    /// The command this row decides.
    CommandId id;
    /// Channels that admit the command.
    ChannelMask allowed;
    /// What the command changes, for review of the table.
    SideEffect sideEffect;
};

/// The rule table: one row per command, in CommandId order.
constexpr std::array<CommandRule, kCommandCount> kCommandTable{{
    {CommandId::Status, kBothChannels, SideEffect::ReadOnly},
    {CommandId::Diag, kBothChannels, SideEffect::ReadOnly},
    {CommandId::WifiSet, kBothChannels, SideEffect::ConfigWrite},
    {CommandId::SafeRestart, kBothChannels, SideEffect::Reboot},
    {CommandId::Ota, kHttpOnly, SideEffect::ImageWrite},
    {CommandId::ConfirmImage, kHttpOnly, SideEffect::ImageConfirm},
    {CommandId::WriteSlot, kHttpOnly, SideEffect::ImageWrite},
    {CommandId::EraseNvs, kHttpOnly, SideEffect::Erase},
    {CommandId::WriteEeprom, kHttpOnly, SideEffect::MemoryWrite},
    {CommandId::WriteExternalFlash, kHttpOnly, SideEffect::MemoryWrite},
    {CommandId::RadioRead, kHttpOnly, SideEffect::ReadOnly},
    {CommandId::RadioControl, kHttpOnly, SideEffect::AudioControl},
    {CommandId::StationsRead, kHttpOnly, SideEffect::ReadOnly},
    {CommandId::StationsWrite, kHttpOnly, SideEffect::ConfigWrite},
    {CommandId::AudioRead, kHttpOnly, SideEffect::ReadOnly},
    {CommandId::AudioWrite, kHttpOnly, SideEffect::AudioControl},
    {CommandId::AnalogOn, kHttpAndButton, SideEffect::AnalogPower},
    {CommandId::AnalogOff, kEveryChannel, SideEffect::AnalogPower},
    {CommandId::AnalogAutoOn, kHttpOnly, SideEffect::ConfigWrite},
    {CommandId::AnalogAutoOff, kBothChannels, SideEffect::ConfigWrite},
    {CommandId::BatteryFittedSet, kHttpOnly, SideEffect::ConfigWrite},
    {CommandId::DspEepromRead, kHttpOnly, SideEffect::AudioControl},
    {CommandId::BoardOptionWrite, kHttpOnly, SideEffect::ConfigWrite},
    {CommandId::DspEepromWrite, kHttpOnly, SideEffect::MemoryWrite},
    {CommandId::BridgeOpen, kHttpOnly, SideEffect::DspDebug},
    {CommandId::BridgeOpenProgram, kHttpOnly, SideEffect::DspDebug},
    {CommandId::BridgeClose, kHttpOnly, SideEffect::DspDebug},
    {CommandId::NetworkRead, kHttpOnly, SideEffect::ReadOnly},
    {CommandId::WifiForget, kHttpOnly, SideEffect::ConfigWrite},
    {CommandId::SystemRead, kHttpOnly, SideEffect::ReadOnly},
    {CommandId::PowerControl, kHttpOnly, SideEffect::AnalogPower},
    {CommandId::TimerRead, kHttpOnly, SideEffect::ReadOnly},
    {CommandId::TimerWrite, kHttpOnly, SideEffect::ConfigWrite},
    {CommandId::RadioCalibrate, kHttpOnly, SideEffect::ConfigWrite},
    {CommandId::DspRead, kHttpOnly, SideEffect::ReadOnly},
    {CommandId::DspWrite, kHttpOnly, SideEffect::AudioControl},
    {CommandId::BluetoothRead, kHttpOnly, SideEffect::ReadOnly},
    {CommandId::BluetoothControl, kHttpOnly, SideEffect::ConfigWrite},
    {CommandId::ClockRead, kHttpOnly, SideEffect::ReadOnly},
    {CommandId::ClockWrite, kHttpOnly, SideEffect::ConfigWrite},
    {CommandId::GrantConfirmConsent, kHttpOnly, SideEffect::ConfigWrite},
    {CommandId::BtStatus, kBothChannels, SideEffect::ReadOnly},
    {CommandId::BtPair, kBothChannels, SideEffect::RadioVisibility},
    {CommandId::FsFormat, kHttpOnly, SideEffect::Erase},
}};

/// The table row of a command, or nothing when the id is not in the table.
// uses-cert: stamp GOLD DAA0-F3E9-33BD-127C
constexpr std::optional<CommandRule> findRule(CommandId id)
{
    for (const CommandRule& rule : kCommandTable) {
        if (rule.id == id) {
            return rule;
        }
    }
    return std::nullopt;
}

/// Decides whether the channel may run the command. An unknown command is
/// refused on every channel, so a missing row can never open a channel.
// uses-cert: stamp GOLD 5D02-6659-172E-B5E4
constexpr Verdict allows(CommandId id, Channel channel)
{
    const std::optional<CommandRule> rule = findRule(id);
    if (!rule || !rule->allowed.contains(channel)) {
        return Verdict::Denied;
    }
    return Verdict::Allowed;
}

/// Number of commands the table admits on the channel.
// uses-cert: stamp GOLD 1424-EBFA-1E59-B126
constexpr std::size_t countAllowedOn(Channel channel)
{
    std::size_t count = 0;
    for (const CommandRule& rule : kCommandTable) {
        if (allows(rule.id, channel) == Verdict::Allowed) {
            ++count;
        }
    }
    return count;
}

// The BLE channel is the least trusted one: the static checks below make the
// build fail if a writing, confirming or erasing command ever reaches it, or
// if the admitted set drifts from the commands the product approved.
static_assert(allows(CommandId::Ota, Channel::Ble) == Verdict::Denied,
              "Ota must not be admitted over BLE");
static_assert(allows(CommandId::ConfirmImage, Channel::Ble) == Verdict::Denied,
              "ConfirmImage must not be admitted over BLE");
static_assert(allows(CommandId::WriteSlot, Channel::Ble) == Verdict::Denied,
              "WriteSlot must not be admitted over BLE");
static_assert(allows(CommandId::EraseNvs, Channel::Ble) == Verdict::Denied,
              "EraseNvs must not be admitted over BLE");
static_assert(allows(CommandId::WriteEeprom, Channel::Ble) == Verdict::Denied,
              "WriteEeprom must not be admitted over BLE");
static_assert(allows(CommandId::WriteExternalFlash, Channel::Ble)
                  == Verdict::Denied,
              "WriteExternalFlash must not be admitted over BLE");
static_assert(allows(CommandId::DspEepromRead, Channel::Ble)
                  == Verdict::Denied,
              "DspEepromRead must not be admitted over BLE");
static_assert(allows(CommandId::BoardOptionWrite, Channel::Ble)
                  == Verdict::Denied,
              "BoardOptionWrite must not be admitted over BLE");
static_assert(allows(CommandId::DspEepromWrite, Channel::Ble)
                  == Verdict::Denied,
              "DspEepromWrite must not be admitted over BLE");
static_assert(allows(CommandId::BridgeOpen, Channel::Ble) == Verdict::Denied,
              "BridgeOpen must not be admitted over BLE");
static_assert(allows(CommandId::BridgeOpenProgram, Channel::Ble)
                  == Verdict::Denied,
              "BridgeOpenProgram must not be admitted over BLE");
static_assert(allows(CommandId::BridgeClose, Channel::Ble) == Verdict::Denied,
              "BridgeClose must not be admitted over BLE");
static_assert(allows(CommandId::RadioRead, Channel::Ble) == Verdict::Denied,
              "RadioRead must not be admitted over BLE");
static_assert(allows(CommandId::RadioControl, Channel::Ble)
                  == Verdict::Denied,
              "RadioControl must not be admitted over BLE");
static_assert(allows(CommandId::StationsRead, Channel::Ble)
                  == Verdict::Denied,
              "StationsRead must not be admitted over BLE");
static_assert(allows(CommandId::StationsWrite, Channel::Ble)
                  == Verdict::Denied,
              "StationsWrite must not be admitted over BLE");
static_assert(allows(CommandId::AudioRead, Channel::Ble) == Verdict::Denied,
              "AudioRead must not be admitted over BLE");
static_assert(allows(CommandId::AudioWrite, Channel::Ble) == Verdict::Denied,
              "AudioWrite must not be admitted over BLE");
static_assert(allows(CommandId::FsFormat, Channel::Ble) == Verdict::Denied,
              "FsFormat must not be admitted over BLE");
static_assert(allows(CommandId::AnalogOn, Channel::Ble) == Verdict::Denied,
              "AnalogOn must not be admitted over BLE");
static_assert(allows(CommandId::AnalogOff, Channel::Ble) == Verdict::Allowed,
              "AnalogOff must be admitted over BLE");
static_assert(allows(CommandId::AnalogAutoOn, Channel::Ble)
                  == Verdict::Denied,
              "AnalogAutoOn must not be admitted over BLE");
static_assert(allows(CommandId::AnalogAutoOff, Channel::Ble)
                  == Verdict::Allowed,
              "AnalogAutoOff must be admitted over BLE");
static_assert(allows(CommandId::BatteryFittedSet, Channel::Ble)
                  == Verdict::Denied,
              "BatteryFittedSet must not be admitted over BLE");
static_assert(allows(CommandId::GrantConfirmConsent, Channel::Ble)
                  == Verdict::Denied,
              "GrantConfirmConsent must not be admitted over BLE");
static_assert(allows(CommandId::Status, Channel::Ble) == Verdict::Allowed,
              "Status must be admitted over BLE");
static_assert(allows(CommandId::Diag, Channel::Ble) == Verdict::Allowed,
              "Diag must be admitted over BLE");
static_assert(allows(CommandId::WifiSet, Channel::Ble) == Verdict::Allowed,
              "WifiSet must be admitted over BLE");
static_assert(allows(CommandId::SafeRestart, Channel::Ble) == Verdict::Allowed,
              "SafeRestart must be admitted over BLE");
static_assert(allows(CommandId::BtStatus, Channel::Ble) == Verdict::Allowed,
              "BtStatus must be admitted over BLE");
static_assert(allows(CommandId::BtPair, Channel::Ble) == Verdict::Allowed,
              "BtPair must be admitted over BLE");
static_assert(countAllowedOn(Channel::Ble) == kBleAllowedCount,
              "BLE must admit exactly the approved commands");
static_assert(allows(CommandId::AnalogOn, Channel::Button)
                  == Verdict::Allowed,
              "AnalogOn must be admitted at the button");
static_assert(allows(CommandId::AnalogOff, Channel::Button)
                  == Verdict::Allowed,
              "AnalogOff must be admitted at the button");
static_assert(countAllowedOn(Channel::Button) == kButtonAllowedCount,
              "the button only switches the radio on and off");

}  // namespace commands
