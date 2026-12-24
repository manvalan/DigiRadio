// uses-cert: stamp-file GOLD B354-27BA-D520-07DF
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
// uses-cert: stamp GOLD 4A36-D096-5591-CC61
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
// uses-cert: stamp GOLD 133F-7DD1-DC3F-C61A
bool isWriting(SideEffect effect)
{
    return effect == SideEffect::ImageWrite
        || effect == SideEffect::ImageConfirm
        || effect == SideEffect::Erase
        || effect == SideEffect::MemoryWrite
        || effect == SideEffect::DspDebug;
}

/// The first command id beyond the enumeration.
// uses-cert: stamp GOLD 42EA-C315-78B1-7A53
CommandId idOutsideTheEnumeration()
{
    return static_cast<CommandId>(commands::kCommandCount);
}

}  // namespace

// uses-cert: stamp GOLD 10D1-8402-47B0-0D06
TEST(CommandRules, EveryCommandIsAllowedOverHttp)
{
    for (const ExpectedVerdicts& expected : kExpected) {
        EXPECT_EQ(commands::allows(expected.id, Channel::Http), expected.http);
    }
}

// uses-cert: stamp GOLD AA79-FBCA-8669-E832
TEST(CommandRules, BleAdmitsOnlyTheApprovedCommands)
{
    for (const ExpectedVerdicts& expected : kExpected) {
        EXPECT_EQ(commands::allows(expected.id, Channel::Ble), expected.ble);
    }
}

// uses-cert: stamp GOLD 2C14-DB7E-EBF7-6E60
TEST(CommandRules, UnknownCommandIsDeniedOnEveryChannel)
{
    EXPECT_EQ(commands::allows(idOutsideTheEnumeration(), Channel::Http),
              Verdict::Denied);
    EXPECT_EQ(commands::allows(idOutsideTheEnumeration(), Channel::Ble),
              Verdict::Denied);
}

// uses-cert: stamp GOLD 5D5A-B9BB-2823-E36B
TEST(CommandRules, EveryWritingCommandIsDeniedOverBle)
{
    for (const commands::CommandRule& rule : commands::kCommandTable) {
        if (isWriting(rule.sideEffect)) {
            EXPECT_EQ(commands::allows(rule.id, Channel::Ble), Verdict::Denied);
        }
    }
}

// uses-cert: stamp GOLD B2CC-7A86-3167-CA96
TEST(CommandRules, TableHasOneRowPerCommandInOrder)
{
    for (std::size_t index = 0; index < commands::kCommandCount; ++index) {
        EXPECT_EQ(commands::kCommandTable[index].id,
                  static_cast<CommandId>(index));
    }
}

// The Bluetooth has these two commands and no other: none hands text to the
// module.
// uses-cert: stamp GOLD 175B-1311-168A-9A6E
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
// uses-cert: stamp GOLD 13F5-6918-A636-57D9
SideEffect effectOf(CommandId id)
{
    return commands::findRule(id).value().sideEffect;
}

}  // namespace

// uses-cert: stamp GOLD F124-1BA3-B682-31FE
TEST(CommandRules, WebCommandsAreAllowedOverHttpAndDeniedOverBle)
{
    for (const CommandId id : kWebCommands) {
        EXPECT_EQ(commands::allows(id, Channel::Http), Verdict::Allowed);
        EXPECT_EQ(commands::allows(id, Channel::Ble), Verdict::Denied);
    }
}

// uses-cert: stamp GOLD 75A2-5BF0-D386-93C9
TEST(CommandRules, WebCommandsRecordWhatTheyChange)
{
    EXPECT_EQ(effectOf(CommandId::RadioRead), SideEffect::ReadOnly);
    EXPECT_EQ(effectOf(CommandId::StationsRead), SideEffect::ReadOnly);
    EXPECT_EQ(effectOf(CommandId::AudioRead), SideEffect::ReadOnly);
    EXPECT_EQ(effectOf(CommandId::StationsWrite), SideEffect::ConfigWrite);
    EXPECT_EQ(effectOf(CommandId::RadioControl), SideEffect::AudioControl);
    EXPECT_EQ(effectOf(CommandId::AudioWrite), SideEffect::AudioControl);
}

// uses-cert: stamp GOLD 6505-51BD-91BF-C3BB
TEST(CommandRules, BleAdmitsAsManyCommandsAsApproved)
{
    EXPECT_EQ(commands::countAllowedOn(Channel::Ble), kBleCommands.size());
    EXPECT_EQ(commands::kBleAllowedCount, kBleCommands.size());
}

// uses-cert: stamp GOLD 8377-D55B-DD3B-FA38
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

// uses-cert: stamp GOLD 6421-F4B6-81BE-48C8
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

// uses-cert: stamp GOLD E74C-2FD6-2E50-EE9C
TEST(CommandRules, FormattingTheFilesystemIsAnEraseOverHttpOnly)
{
    EXPECT_EQ(commands::allows(CommandId::FsFormat, Channel::Ble),
              Verdict::Denied);
    EXPECT_EQ(effectOf(CommandId::FsFormat), SideEffect::Erase);
}

// The preference rows store configuration; only removing it works over BLE.
// uses-cert: stamp GOLD A3CC-F846-B181-5D3C
TEST(CommandRules, AnalogAutoRowsStoreConfiguration)
{
    EXPECT_EQ(commands::allows(CommandId::AnalogAutoOn, Channel::Ble),
              Verdict::Denied);
    EXPECT_EQ(commands::allows(CommandId::AnalogAutoOff, Channel::Ble),
              Verdict::Allowed);
    EXPECT_EQ(effectOf(CommandId::AnalogAutoOn), SideEffect::ConfigWrite);
    EXPECT_EQ(effectOf(CommandId::AnalogAutoOff), SideEffect::ConfigWrite);
}

// uses-cert: stamp GOLD C815-B147-F947-10A4
TEST(CommandRules, BatteryFittedIsAStoredSettingSetOverHttpOnly)
{
    EXPECT_EQ(commands::allows(CommandId::BatteryFittedSet, Channel::Ble),
              Verdict::Denied);
    EXPECT_EQ(effectOf(CommandId::BatteryFittedSet), SideEffect::ConfigWrite);
}

// The chapter 5 commands change the board, U14 or the DSP: HTTP only.
// uses-cert: stamp GOLD 86A0-76C3-275E-F7B8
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
// uses-cert: stamp GOLD F0DB-48DF-705A-933D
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

// uses-cert: stamp GOLD 081F-EB90-D8BB-A3DD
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

// uses-cert: stamp GOLD E39F-11F6-B2F2-2D22
TEST(CommandRules, TheExtendedRouteCommandsRecordWhatTheyChange)
{
    for (const ExpectedEffect& expected : kRouteCommands) {
        EXPECT_EQ(effectOf(expected.id), expected.effect);
    }
}

// uses-cert: stamp GOLD 8615-D06A-3E71-43B5
TEST(CommandRules, TheExtendedRouteCommandsAreServedOverHttpOnly)
{
    for (const ExpectedEffect& expected : kRouteCommands) {
        EXPECT_EQ(commands::allows(expected.id, Channel::Http),
                  Verdict::Allowed);
        EXPECT_EQ(commands::allows(expected.id, Channel::Ble),
                  Verdict::Denied);
    }
}
