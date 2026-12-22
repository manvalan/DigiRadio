// uses-cert: stamp-file GOLD B214-542B-D2D4-A84F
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
// uses-cert: stamp GOLD 6B8E-F45A-B64D-7807
CommandId idOutsideTheEnumeration()
{
    return static_cast<CommandId>(commands::kCommandCount);
}

}  // namespace

// uses-cert: stamp GOLD EB57-EA91-7FD9-DA46
TEST(BleCommandFilter, EveryForbiddenCommandIsDeniedOverBle)
{
    const BleCommandFilter filter;
    for (const CommandId id : kForbiddenOverBle) {
        EXPECT_EQ(filter.check(id), Verdict::Denied);
    }
}

// uses-cert: stamp GOLD 1A37-4CA6-C0EC-9B84
TEST(BleCommandFilter, EveryAdmittedCommandIsAllowedOverBle)
{
    const BleCommandFilter filter;
    for (const CommandId id : kAdmittedOverBle) {
        EXPECT_EQ(filter.check(id), Verdict::Allowed);
    }
}

// uses-cert: stamp GOLD 416F-81E3-977F-3E21
TEST(BleCommandFilter, CommandOutsideTheEnumerationIsDenied)
{
    const BleCommandFilter filter;
    EXPECT_EQ(filter.check(idOutsideTheEnumeration()), Verdict::Denied);
}

// uses-cert: stamp GOLD 9A1B-5CCE-F5A2-3072
TEST(BleCommandFilter, ForbiddenOverBleCommandsStayOnHttp)
{
    for (const CommandId id : kForbiddenOverBle) {
        EXPECT_EQ(commands::allows(id, Channel::Http), Verdict::Allowed);
    }
}

// uses-cert: stamp GOLD FD1F-CF27-97AC-F0B5
TEST(BleCommandFilter, FilterAgreesWithTheRegistryOnTheBleChannel)
{
    const BleCommandFilter filter;
    for (std::size_t index = 0; index < commands::kCommandCount; ++index) {
        const auto id = static_cast<CommandId>(index);
        EXPECT_EQ(filter.check(id), commands::allows(id, Channel::Ble));
    }
}
