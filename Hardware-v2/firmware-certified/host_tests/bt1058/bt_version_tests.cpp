// uses-cert: stamp-file GOLD 617D-00EC-07BF-7B65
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
// uses-cert: stamp GOLD 1897-EA01-8256-87BA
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
// uses-cert: stamp GOLD 7AF1-102D-1161-CE24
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
// uses-cert: stamp GOLD 043D-6940-3647-706B
TEST(ModuleFirmwareTest, AnUnknownTextIsBounded)
{
    const std::string text(bt1058::kBtVersionTextMax + 1, 'x');
    const auto read = std::get<UnknownFirmware>(parseModuleFirmware(text));
    EXPECT_EQ(read.text, std::string(bt1058::kBtVersionTextMax, 'x'));
}

/// The role command of each known version, and both, MODCFG first, on an
/// unknown one.
// uses-cert: stamp GOLD F1B4-6483-725D-D4AC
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
