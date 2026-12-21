// uses-cert: stamp-file GOLD D782-6594-79B5-3864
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
}};

/// True when the side effect writes, erases or confirms an image or a memory,
/// which the product never admits over BLE. Configuration and restart
/// commands are not writing in this sense: the product admits them on purpose.
// uses-cert: stamp GOLD 1E05-F4D6-F60F-1ADB
bool isWriting(SideEffect effect)
{
    return effect == SideEffect::ImageWrite
        || effect == SideEffect::ImageConfirm
        || effect == SideEffect::Erase
        || effect == SideEffect::MemoryWrite;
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

// uses-cert: stamp GOLD 14EE-94D3-9D6E-C9F3
TEST(CommandRules, BleAdmitsOnlyStatusDiagWifiSetAndSafeRestart)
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

namespace {

/// The radio, stations and audio commands, all served over HTTP only.
constexpr std::array kWebCommands{
    CommandId::RadioRead,     CommandId::RadioControl,
    CommandId::StationsRead,  CommandId::StationsWrite,
    CommandId::AudioRead,     CommandId::AudioWrite};

/// The commands the product admits over BLE.
constexpr std::array kBleCommands{CommandId::Status, CommandId::Diag,
                                  CommandId::WifiSet,
                                  CommandId::SafeRestart};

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

// uses-cert: stamp GOLD 8A8B-C890-CEAF-C2CC
TEST(CommandRules, BleStillAdmitsFourCommands)
{
    EXPECT_EQ(commands::countAllowedOn(Channel::Ble), kBleCommands.size());
    EXPECT_EQ(commands::kBleAllowedCount, kBleCommands.size());
}

// uses-cert: stamp GOLD 315D-8C16-6388-B2A3
TEST(CommandRules, WebCommandsFollowTheExistingRowsInOrder)
{
    std::size_t index =
        static_cast<std::size_t>(CommandId::WriteExternalFlash);
    for (const CommandId id : kWebCommands) {
        ++index;
        EXPECT_EQ(commands::kCommandTable.at(index).id, id);
    }
    EXPECT_EQ(index + 1, commands::kCommandCount);
}
