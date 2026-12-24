// uses-cert: stamp-file GOLD 3225-CAAE-A9BA-2D69
/// @file
/// Host tests of the BLE command filter: which commands the maintenance BLE
/// may run, and which the HTTP interface runs without the same limit.

#include <array>
#include <cstddef>
#include <cstdint>

#include <gtest/gtest.h>

#include "ble_maint/ble_command_filter.hpp"
#include "commands/command_constants.hpp"
#include "commands/command_rules.hpp"

namespace {

using ble_maint::BleCommandFilter;
using commands::Channel;
using commands::CommandId;
using commands::Verdict;

/// Commands the BLE channel must refuse: each writes, confirms, erases or
/// powers the analog domain on.
constexpr std::array kForbiddenOverBle{
    CommandId::Ota,
    CommandId::ConfirmImage,
    CommandId::WriteSlot,
    CommandId::EraseNvs,
    CommandId::WriteEeprom,
    CommandId::WriteExternalFlash,
    CommandId::AnalogOn,
    CommandId::AnalogAutoOn,
    CommandId::DspEepromRead,
    CommandId::BoardOptionWrite,
    CommandId::DspEepromWrite,
    CommandId::BridgeOpen,
    CommandId::BridgeOpenProgram,
    CommandId::BridgeClose,
};

/// Commands the BLE channel admits: three reads, two approved configuration
/// or restart commands, switching the analog domain or its automatic power-on
/// off, and the pairing of the Bluetooth. Every BLE command runs after the
/// secure session, so none is open to a stranger.
constexpr std::array kAdmittedOverBle{
    CommandId::Status,
    CommandId::Diag,
    CommandId::WifiSet,
    CommandId::SafeRestart,
    CommandId::AnalogOff,
    CommandId::AnalogAutoOff,
    CommandId::BtStatus,
    CommandId::BtPair,
};

/// The first command id beyond the enumeration.
// uses-cert: stamp GOLD 4334-E070-10C4-07F3
CommandId idOutsideTheEnumeration()
{
    return static_cast<CommandId>(commands::kCommandCount);
}

}  // namespace

// uses-cert: stamp GOLD EED6-5020-6FB2-C0A2
TEST(BleCommandFilter, EveryForbiddenCommandIsDeniedOverBle)
{
    const BleCommandFilter filter;
    for (const CommandId id : kForbiddenOverBle) {
        EXPECT_EQ(filter.check(id), Verdict::Denied);
    }
}

// uses-cert: stamp GOLD 7CBC-6568-0E20-AD8C
TEST(BleCommandFilter, EveryAdmittedCommandIsAllowedOverBle)
{
    const BleCommandFilter filter;
    for (const CommandId id : kAdmittedOverBle) {
        EXPECT_EQ(filter.check(id), Verdict::Allowed);
    }
}

// uses-cert: stamp GOLD 71FC-627F-723F-96DE
TEST(BleCommandFilter, CommandOutsideTheEnumerationIsDenied)
{
    const BleCommandFilter filter;
    EXPECT_EQ(filter.check(idOutsideTheEnumeration()), Verdict::Denied);
}

// uses-cert: stamp GOLD 9D5D-5F1B-F72B-294A
TEST(BleCommandFilter, ForbiddenOverBleCommandsStayOnHttp)
{
    for (const CommandId id : kForbiddenOverBle) {
        EXPECT_EQ(commands::allows(id, Channel::Http), Verdict::Allowed);
    }
}

// uses-cert: stamp GOLD D61A-AF41-9E04-2A84
TEST(BleCommandFilter, FilterAgreesWithTheRegistryOnTheBleChannel)
{
    const BleCommandFilter filter;
    for (std::size_t index = 0; index < commands::kCommandCount; ++index) {
        const auto id = static_cast<CommandId>(index);
        EXPECT_EQ(filter.check(id), commands::allows(id, Channel::Ble));
    }
}
