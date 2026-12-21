// uses-cert: stamp-file GOLD 6631-E2D2-CCF9-C439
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
