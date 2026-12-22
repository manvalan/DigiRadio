// uses-cert: stamp-file GOLD B20C-3BCA-BDB2-546D
/// @file
/// Host tests of the command registry: every command on every channel.

#include <array>
#include <cstddef>

#include <gtest/gtest.h>

#include "commands/command_constants.hpp"
#include "commands/command_rules.hpp"

namespace {

using commands::Channel;
using commands::CommandId;
using commands::SideEffect;
using commands::Verdict;

/// The verdicts one command must get on each channel, written by hand.
// uses-cert: stamp GOLD BB61-CF62-AA40-6280
struct ExpectedVerdicts {
    /// The command under test.
    CommandId id;
    /// Verdict over HTTP.
    Verdict http;
    /// Verdict over BLE.
    Verdict ble;
};

/// Every command with the verdict the product requires on each channel.
constexpr std::array<ExpectedVerdicts, commands::kCommandCount> kExpected{{
    {CommandId::Status, Verdict::Allowed, Verdict::Allowed},
    {CommandId::Diag, Verdict::Allowed, Verdict::Allowed},
    {CommandId::WifiSet, Verdict::Allowed, Verdict::Allowed},
    {CommandId::SafeRestart, Verdict::Allowed, Verdict::Allowed},
    {CommandId::Ota, Verdict::Allowed, Verdict::Denied},
    {CommandId::ConfirmImage, Verdict::Allowed, Verdict::Denied},
    {CommandId::WriteSlot, Verdict::Allowed, Verdict::Denied},
    {CommandId::EraseNvs, Verdict::Allowed, Verdict::Denied},
    {CommandId::WriteEeprom, Verdict::Allowed, Verdict::Denied},
    {CommandId::WriteExternalFlash, Verdict::Allowed, Verdict::Denied},
    {CommandId::AnalogOn, Verdict::Allowed, Verdict::Denied},
    {CommandId::AnalogOff, Verdict::Allowed, Verdict::Allowed},
    {CommandId::RadioRead, Verdict::Allowed, Verdict::Denied},
    {CommandId::RadioControl, Verdict::Allowed, Verdict::Denied},
    {CommandId::StationsRead, Verdict::Allowed, Verdict::Denied},
    {CommandId::StationsWrite, Verdict::Allowed, Verdict::Denied},
    {CommandId::AudioRead, Verdict::Allowed, Verdict::Denied},
    {CommandId::AudioWrite, Verdict::Allowed, Verdict::Denied},
    {CommandId::AnalogAutoOn, Verdict::Allowed, Verdict::Denied},
    {CommandId::AnalogAutoOff, Verdict::Allowed, Verdict::Allowed},
    {CommandId::BatteryFittedSet, Verdict::Allowed, Verdict::Denied},
    {CommandId::DspEepromRead, Verdict::Allowed, Verdict::Denied},
    {CommandId::BoardOptionWrite, Verdict::Allowed, Verdict::Denied},
    {CommandId::DspEepromWrite, Verdict::Allowed, Verdict::Denied},
    {CommandId::BridgeOpen, Verdict::Allowed, Verdict::Denied},
    {CommandId::BridgeOpenProgram, Verdict::Allowed, Verdict::Denied},
    {CommandId::BridgeClose, Verdict::Allowed, Verdict::Denied},
    {CommandId::NetworkRead, Verdict::Allowed, Verdict::Denied},
    {CommandId::WifiForget, Verdict::Allowed, Verdict::Denied},
    {CommandId::SystemRead, Verdict::Allowed, Verdict::Denied},
    {CommandId::PowerControl, Verdict::Allowed, Verdict::Denied},
    {CommandId::TimerRead, Verdict::Allowed, Verdict::Denied},
    {CommandId::TimerWrite, Verdict::Allowed, Verdict::Denied},
    {CommandId::RadioCalibrate, Verdict::Allowed, Verdict::Denied},
    {CommandId::DspRead, Verdict::Allowed, Verdict::Denied},
    {CommandId::DspWrite, Verdict::Allowed, Verdict::Denied},
    {CommandId::BluetoothRead, Verdict::Allowed, Verdict::Denied},
    {CommandId::BluetoothControl, Verdict::Allowed, Verdict::Denied},
    {CommandId::ClockRead, Verdict::Allowed, Verdict::Denied},
    {CommandId::ClockWrite, Verdict::Allowed, Verdict::Denied},
    {CommandId::GrantConfirmConsent, Verdict::Allowed, Verdict::Denied},
    {CommandId::BtStatus, Verdict::Allowed, Verdict::Allowed},
    {CommandId::BtPair, Verdict::Allowed, Verdict::Allowed},
    {CommandId::FsFormat, Verdict::Allowed, Verdict::Denied},
}};

/// True when the side effect writes, erases or confirms an image or a memory,
/// or opens the DSP bridge, which the product never admits over BLE.
/// Configuration and restart commands are not writing in this sense: the
/// product admits them on purpose.
// uses-cert: stamp GOLD 44A0-6FD3-3145-A09A
bool isWriting(SideEffect effect)
{
    return effect == SideEffect::ImageWrite
        || effect == SideEffect::ImageConfirm
        || effect == SideEffect::Erase
        || effect == SideEffect::MemoryWrite
        || effect == SideEffect::DspDebug;
}

/// The first command id beyond the enumeration.
// uses-cert: stamp GOLD 437A-2078-2F44-F571
CommandId idOutsideTheEnumeration()
{
    return static_cast<CommandId>(commands::kCommandCount);
}

}  // namespace

// uses-cert: stamp GOLD BA90-6F61-6576-DD7A
TEST(CommandRules, EveryCommandIsAllowedOverHttp)
{
    for (const ExpectedVerdicts& expected : kExpected) {
        EXPECT_EQ(commands::allows(expected.id, Channel::Http), expected.http);
    }
}

// uses-cert: stamp GOLD 2907-7D8F-24A6-CFE3
TEST(CommandRules, BleAdmitsOnlyTheApprovedCommands)
{
    for (const ExpectedVerdicts& expected : kExpected) {
        EXPECT_EQ(commands::allows(expected.id, Channel::Ble), expected.ble);
    }
}

// uses-cert: stamp GOLD 32AD-9E5C-CB92-3FF2
TEST(CommandRules, UnknownCommandIsDeniedOnEveryChannel)
{
    EXPECT_EQ(commands::allows(idOutsideTheEnumeration(), Channel::Http),
              Verdict::Denied);
    EXPECT_EQ(commands::allows(idOutsideTheEnumeration(), Channel::Ble),
              Verdict::Denied);
}

// uses-cert: stamp GOLD 1F77-0368-AD68-E7FA
TEST(CommandRules, EveryWritingCommandIsDeniedOverBle)
{
    for (const commands::CommandRule& rule : commands::kCommandTable) {
        if (isWriting(rule.sideEffect)) {
            EXPECT_EQ(commands::allows(rule.id, Channel::Ble), Verdict::Denied);
        }
    }
}

// uses-cert: stamp GOLD D9F6-1FCA-EC8B-F20C
TEST(CommandRules, TableHasOneRowPerCommandInOrder)
{
    for (std::size_t index = 0; index < commands::kCommandCount; ++index) {
        EXPECT_EQ(commands::kCommandTable[index].id,
                  static_cast<CommandId>(index));
    }
}

// The Bluetooth has these two commands and no other: none hands text to the
// module.
// uses-cert: stamp GOLD DCF9-F6D0-F429-D6C3
TEST(CommandRules, TheBluetoothHasNoPassthroughCommand)
{
    const auto first = static_cast<std::size_t>(CommandId::BtStatus);
    const auto second = static_cast<std::size_t>(CommandId::BtPair);
    ASSERT_EQ(second + 2, commands::kCommandCount);
    ASSERT_EQ(first + 1, second);
    EXPECT_EQ(commands::kCommandTable[first].sideEffect, SideEffect::ReadOnly);
    EXPECT_EQ(commands::kCommandTable[second].sideEffect,
              SideEffect::RadioVisibility);
}

namespace {

/// The radio, stations and audio commands, all served over HTTP only.
constexpr std::array kWebCommands{
    CommandId::RadioRead,     CommandId::RadioControl,
    CommandId::StationsRead,  CommandId::StationsWrite,
    CommandId::AudioRead,     CommandId::AudioWrite};

/// The commands the product admits over BLE.
constexpr std::array kBleCommands{
    CommandId::Status,      CommandId::Diag,      CommandId::WifiSet,
    CommandId::SafeRestart, CommandId::AnalogOff, CommandId::AnalogAutoOff,
    CommandId::BtStatus,    CommandId::BtPair};

/// The side effect the table records for the command.
// uses-cert: stamp GOLD 3FBC-1F49-C1CD-19C4
SideEffect effectOf(CommandId id)
{
    return commands::findRule(id).value().sideEffect;
}

}  // namespace

// uses-cert: stamp GOLD 01BA-162A-A5E1-165B
TEST(CommandRules, WebCommandsAreAllowedOverHttpAndDeniedOverBle)
{
    for (const CommandId id : kWebCommands) {
        EXPECT_EQ(commands::allows(id, Channel::Http), Verdict::Allowed);
        EXPECT_EQ(commands::allows(id, Channel::Ble), Verdict::Denied);
    }
}

// uses-cert: stamp GOLD 57A5-8892-2599-2D70
TEST(CommandRules, WebCommandsRecordWhatTheyChange)
{
    EXPECT_EQ(effectOf(CommandId::RadioRead), SideEffect::ReadOnly);
    EXPECT_EQ(effectOf(CommandId::StationsRead), SideEffect::ReadOnly);
    EXPECT_EQ(effectOf(CommandId::AudioRead), SideEffect::ReadOnly);
    EXPECT_EQ(effectOf(CommandId::StationsWrite), SideEffect::ConfigWrite);
    EXPECT_EQ(effectOf(CommandId::RadioControl), SideEffect::AudioControl);
    EXPECT_EQ(effectOf(CommandId::AudioWrite), SideEffect::AudioControl);
}

// uses-cert: stamp GOLD 0ABB-6F86-CF0E-C911
TEST(CommandRules, BleAdmitsAsManyCommandsAsApproved)
{
    EXPECT_EQ(commands::countAllowedOn(Channel::Ble), kBleCommands.size());
    EXPECT_EQ(commands::kBleAllowedCount, kBleCommands.size());
}

// uses-cert: stamp GOLD 6A23-6406-501F-C96D
TEST(CommandRules, WebCommandsFollowTheExistingRowsInOrder)
{
    std::size_t index =
        static_cast<std::size_t>(CommandId::WriteExternalFlash);
    for (const CommandId id : kWebCommands) {
        ++index;
        EXPECT_EQ(commands::kCommandTable.at(index).id, id);
    }
    EXPECT_EQ(index + 1, static_cast<std::size_t>(CommandId::AnalogOn));
}

// uses-cert: stamp GOLD 8C03-97C1-E47F-9AF5
TEST(CommandRules, AnalogOnIsHttpOnlyAndAnalogOffIsOnBothChannels)
{
    EXPECT_EQ(commands::allows(CommandId::AnalogOn, Channel::Http),
              Verdict::Allowed);
    EXPECT_EQ(commands::allows(CommandId::AnalogOn, Channel::Ble),
              Verdict::Denied);
    EXPECT_EQ(commands::allows(CommandId::AnalogOff, Channel::Http),
              Verdict::Allowed);
    EXPECT_EQ(commands::allows(CommandId::AnalogOff, Channel::Ble),
              Verdict::Allowed);
    EXPECT_EQ(effectOf(CommandId::AnalogOn), SideEffect::AnalogPower);
    EXPECT_EQ(effectOf(CommandId::AnalogOff), SideEffect::AnalogPower);
}

// uses-cert: stamp GOLD ECCF-D3B1-9ED3-03B4
TEST(CommandRules, FormattingTheFilesystemIsAnEraseOverHttpOnly)
{
    EXPECT_EQ(commands::allows(CommandId::FsFormat, Channel::Ble),
              Verdict::Denied);
    EXPECT_EQ(effectOf(CommandId::FsFormat), SideEffect::Erase);
}

// The preference rows store configuration; only removing it works over BLE.
// uses-cert: stamp GOLD F155-560B-7D53-D7D4
TEST(CommandRules, AnalogAutoRowsStoreConfiguration)
{
    EXPECT_EQ(commands::allows(CommandId::AnalogAutoOn, Channel::Ble),
              Verdict::Denied);
    EXPECT_EQ(commands::allows(CommandId::AnalogAutoOff, Channel::Ble),
              Verdict::Allowed);
    EXPECT_EQ(effectOf(CommandId::AnalogAutoOn), SideEffect::ConfigWrite);
    EXPECT_EQ(effectOf(CommandId::AnalogAutoOff), SideEffect::ConfigWrite);
}

// uses-cert: stamp GOLD 3B0B-530E-9001-3B23
TEST(CommandRules, BatteryFittedIsAStoredSettingSetOverHttpOnly)
{
    EXPECT_EQ(commands::allows(CommandId::BatteryFittedSet, Channel::Ble),
              Verdict::Denied);
    EXPECT_EQ(effectOf(CommandId::BatteryFittedSet), SideEffect::ConfigWrite);
}

// The chapter 5 commands change the board, U14 or the DSP: HTTP only.
// uses-cert: stamp GOLD 9E4E-EFB5-14A2-5673
TEST(CommandRules, DspAndBoardCommandsRecordWhatTheyChange)
{
    EXPECT_EQ(effectOf(CommandId::BoardOptionWrite), SideEffect::ConfigWrite);
    EXPECT_EQ(effectOf(CommandId::DspEepromRead), SideEffect::AudioControl);
    EXPECT_EQ(effectOf(CommandId::DspEepromWrite), SideEffect::MemoryWrite);
    EXPECT_EQ(effectOf(CommandId::BridgeOpen), SideEffect::DspDebug);
    EXPECT_EQ(effectOf(CommandId::BridgeOpenProgram), SideEffect::DspDebug);
    EXPECT_EQ(effectOf(CommandId::BridgeClose), SideEffect::DspDebug);
}

namespace {

/// One command of the extended routes and what the table says it changes.
// uses-cert: stamp GOLD BD0D-51F5-54D7-710C
struct ExpectedEffect {
    /// The command under test.
    CommandId id;
    /// What the command changes.
    SideEffect effect;
};

/// The commands of the extended routes, in the order of the table.
constexpr std::array kRouteCommands{
    ExpectedEffect{CommandId::NetworkRead, SideEffect::ReadOnly},
    ExpectedEffect{CommandId::WifiForget, SideEffect::ConfigWrite},
    ExpectedEffect{CommandId::SystemRead, SideEffect::ReadOnly},
    ExpectedEffect{CommandId::PowerControl, SideEffect::AnalogPower},
    ExpectedEffect{CommandId::TimerRead, SideEffect::ReadOnly},
    ExpectedEffect{CommandId::TimerWrite, SideEffect::ConfigWrite},
    ExpectedEffect{CommandId::RadioCalibrate, SideEffect::ConfigWrite},
    ExpectedEffect{CommandId::DspRead, SideEffect::ReadOnly},
    ExpectedEffect{CommandId::DspWrite, SideEffect::AudioControl},
    ExpectedEffect{CommandId::BluetoothRead, SideEffect::ReadOnly},
    ExpectedEffect{CommandId::BluetoothControl, SideEffect::ConfigWrite},
    ExpectedEffect{CommandId::ClockRead, SideEffect::ReadOnly},
    ExpectedEffect{CommandId::ClockWrite, SideEffect::ConfigWrite}};

}  // namespace

// uses-cert: stamp GOLD 4D18-D36A-7493-DE65
TEST(CommandRules, TheExtendedRouteCommandsFollowTheTableInOrder)
{
    std::size_t index =
        static_cast<std::size_t>(CommandId::BridgeClose);
    for (const ExpectedEffect& expected : kRouteCommands) {
        ++index;
        EXPECT_EQ(commands::kCommandTable.at(index).id, expected.id);
    }
    // The commands of the boot routes come after them.
    EXPECT_EQ(commands::kCommandTable.at(index + 1).id,
              CommandId::GrantConfirmConsent);
}

// uses-cert: stamp GOLD 2262-F1D7-C01A-B8E5
TEST(CommandRules, TheExtendedRouteCommandsRecordWhatTheyChange)
{
    for (const ExpectedEffect& expected : kRouteCommands) {
        EXPECT_EQ(effectOf(expected.id), expected.effect);
    }
}

// uses-cert: stamp GOLD 9A05-5121-272B-1DB0
TEST(CommandRules, TheExtendedRouteCommandsAreServedOverHttpOnly)
{
    for (const ExpectedEffect& expected : kRouteCommands) {
        EXPECT_EQ(commands::allows(expected.id, Channel::Http),
                  Verdict::Allowed);
        EXPECT_EQ(commands::allows(expected.id, Channel::Ble),
                  Verdict::Denied);
    }
}
