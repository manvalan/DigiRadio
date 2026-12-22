// uses-cert: stamp-file GOLD 34F0-D968-D130-6819
/// @file
/// Tests of the firmware version of the BT1058.
#include <gtest/gtest.h>

#include <string>
#include <string_view>
#include <vector>

#include "bt1058/bt_module_firmware.hpp"
#include "bt1058/bt_version_constants.hpp"

namespace {

using bt1058::KnownFirmware;
using bt1058::ModuleFirmware;
using bt1058::parseModuleFirmware;
using bt1058::UnknownFirmware;

/// The two known versions are read from the second field of +VER.
// uses-cert: stamp GOLD 4E88-37AA-0F08-A4C4
TEST(ModuleFirmwareTest, TheKnownVersionsAreRecognised)
{
    EXPECT_EQ(parseModuleFirmware("FSC-BT1058,V2.1.0,20260101"),
              ModuleFirmware{KnownFirmware::V2_1_0});
    EXPECT_EQ(parseModuleFirmware("FSC-BT1058,V2.1.2,20260923"),
              ModuleFirmware{KnownFirmware::V2_1_2});
    EXPECT_EQ(parseModuleFirmware("FSC-BT1058,V2.1.2"),
              ModuleFirmware{KnownFirmware::V2_1_2});
}

/// Newer, older, longer and field-less texts are unknown and kept.
// uses-cert: stamp GOLD FCA2-50CE-0D3A-F4B3
TEST(ModuleFirmwareTest, AnythingElseIsUnknownWithItsText)
{
    for (const std::string_view text :
         {"FSC-BT1058,V2.0.4,20260109", "FSC-BT1058,V2.1.20,20270101",
          "FSC-BT1058,V3.0.0", "V2.1.0", "1", ""}) {
        EXPECT_EQ(parseModuleFirmware(text),
                  ModuleFirmware{UnknownFirmware{std::string(text)}})
            << text;
    }
}

/// A long text is cut.
// uses-cert: stamp GOLD 44A6-8160-B7CB-F8AD
TEST(ModuleFirmwareTest, AnUnknownTextIsBounded)
{
    const std::string text(bt1058::kBtVersionTextMax + 1, 'x');
    const auto read = std::get<UnknownFirmware>(parseModuleFirmware(text));
    EXPECT_EQ(read.text, std::string(bt1058::kBtVersionTextMax, 'x'));
}

/// The role command of each known version, and both, MODCFG first, on an
/// unknown one.
// uses-cert: stamp GOLD 417F-B9EE-15CF-9F49
TEST(ModuleFirmwareTest, EachVersionHasItsRoleCommands)
{
    using bt1058::RoleCommand;
    const auto roles = [](const ModuleFirmware& firmware) {
        const auto order = bt1058::roleCommands(firmware);
        return std::vector<RoleCommand>(order.begin(), order.end());
    };
    EXPECT_EQ(roles(KnownFirmware::V2_1_0),
              (std::vector{RoleCommand::ModcfgSource}));
    EXPECT_EQ(roles(KnownFirmware::V2_1_2),
              (std::vector{RoleCommand::ProfileSource}));
    EXPECT_EQ(roles(UnknownFirmware{}),
              (std::vector{RoleCommand::ModcfgSource,
                           RoleCommand::ProfileSource}));
}

}  // namespace
