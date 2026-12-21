// uses-cert: stamp-file GOLD 18EE-4BA0-5083-41A5
/// @file
/// Tests of the AT lines and of the device name of the BT1058.
#include <gtest/gtest.h>

#include <array>
#include <string>
#include <string_view>

#include "bt1058/bt_at_line.hpp"
#include "bt1058/bt_constants.hpp"
#include "bt1058/bt_device_name.hpp"

namespace {

using bt1058::BtAtCommand;
using bt1058::BtNameError;
using bt1058::NameSuffix;

constexpr char kGoodName[] = "DigiRadio";

/// Name that the tests know is valid.
// uses-cert: stamp GOLD E565-6F37-7A84-512B
bt1058::BtDeviceName goodName()
{
    return *bt1058::BtDeviceName::create(kGoodName);
}

}  // namespace

/// Each command is the exact line the module expects, ended by CR LF.
// uses-cert: stamp GOLD 5CEE-9B58-B874-961D
TEST(BtAtLineTest, EachCommandIsItsExactLine)
{
    EXPECT_EQ(bt1058::atLine(BtAtCommand::Ping), "AT\r\n");
    EXPECT_EQ(bt1058::atLine(BtAtCommand::Version), "AT+VER\r\n");
    EXPECT_EQ(bt1058::atLine(BtAtCommand::Address), "AT+ADDR\r\n");
    EXPECT_EQ(bt1058::atLine(BtAtCommand::NameGet), "AT+NAME\r\n");
    EXPECT_EQ(bt1058::atLine(BtAtCommand::ModeGet), "AT+MODCFG\r\n");
    EXPECT_EQ(bt1058::atLine(BtAtCommand::ModeSetSource), "AT+MODCFG=1\r\n");
    EXPECT_EQ(bt1058::atLine(BtAtCommand::AuxGet), "AT+AUXCFG\r\n");
    EXPECT_EQ(bt1058::atLine(BtAtCommand::AuxSetI2s), "AT+AUXCFG=3\r\n");
    EXPECT_EQ(bt1058::atLine(BtAtCommand::I2sGet), "AT+I2SCFG\r\n");
    EXPECT_EQ(bt1058::atLine(BtAtCommand::I2sSetSlave48k),
              "AT+I2SCFG=35\r\n");
    EXPECT_EQ(bt1058::atLine(BtAtCommand::PairOn), "AT+PAIR=1\r\n");
    EXPECT_EQ(bt1058::atLine(BtAtCommand::PairOff), "AT+PAIR=0\r\n");
    EXPECT_EQ(bt1058::atLine(BtAtCommand::A2dpStatus), "AT+A2DPSTAT\r\n");
    EXPECT_EQ(bt1058::atLine(BtAtCommand::A2dpDisconnect), "AT+A2DPDISC\r\n");
    EXPECT_EQ(bt1058::atLine(BtAtCommand::A2dpAudioOn), "AT+A2DPAUDIO=1\r\n");
    EXPECT_EQ(bt1058::atLine(BtAtCommand::A2dpAudioOff),
              "AT+A2DPAUDIO=0\r\n");
    EXPECT_EQ(bt1058::atLine(BtAtCommand::Reboot), "AT+REBOOT\r\n");
}

/// Every line ends with exactly one CR LF, so that one send is one command.
// uses-cert: stamp GOLD 849F-13B9-43BF-23AD
TEST(BtAtLineTest, EveryLineHasExactlyOneEnd)
{
    for (int index = 0; index <= static_cast<int>(BtAtCommand::Reboot);
         ++index) {
        const std::string_view line =
            bt1058::atLine(static_cast<BtAtCommand>(index));

        EXPECT_TRUE(line.ends_with("\r\n")) << index;
        EXPECT_EQ(line.find("\r\n"), line.size() - 2) << index;
    }
}

/// The name line carries the name and says whether the module adds the end
/// of its address.
// uses-cert: stamp GOLD FFC7-FC9F-5043-C386
TEST(BtAtLineTest, NameLineCarriesTheNameAndTheSuffixChoice)
{
    EXPECT_EQ(bt1058::nameSetLine(goodName(), NameSuffix::None),
              "AT+NAME=DigiRadio,0\r\n");
    EXPECT_EQ(bt1058::nameSetLine(goodName(), NameSuffix::Mac),
              "AT+NAME=DigiRadio,1\r\n");
}

/// A name of one byte and one of the longest size are valid.
// uses-cert: stamp GOLD 9985-A81A-9843-A46C
TEST(BtDeviceNameTest, AcceptsTheShortestAndTheLongestName)
{
    EXPECT_TRUE(bt1058::BtDeviceName::create("A").has_value());
    EXPECT_TRUE(bt1058::BtDeviceName::create(
                    std::string(bt1058::kBtNameMaxBytes, 'x'))
                    .has_value());
}

/// An empty name and one byte too many are refused, each with its reason.
// uses-cert: stamp GOLD 68E9-02D8-112B-9154
TEST(BtDeviceNameTest, RefusesAnEmptyAndAnOverlongName)
{
    EXPECT_EQ(bt1058::BtDeviceName::create("").error(), BtNameError::Empty);
    EXPECT_EQ(bt1058::BtDeviceName::create(
                  std::string(bt1058::kBtNameMaxBytes + 1, 'x'))
                  .error(),
              BtNameError::TooLong);
}

/// A comma, a CR or LF, a control byte and a byte above ASCII are refused:
/// none can end up in a line as a second argument or a second command.
// uses-cert: stamp GOLD 5A93-7999-FCAD-300D
TEST(BtDeviceNameTest, RefusesCharactersThatCouldInjectACommand)
{
    const auto bad = std::to_array<std::string_view>(
        {"a,1", "a\rAT", "a\nAT", "a\x01", "a\x7F", "a\xC3\xA9"});

    for (const std::string_view text : bad) {
        const auto result = bt1058::BtDeviceName::create(text);

        ASSERT_FALSE(result.has_value()) << text;
        EXPECT_EQ(result.error(), BtNameError::BadCharacter) << text;
    }
}

/// A name with a space and punctuation, such as the product name, is valid.
// uses-cert: stamp GOLD C846-34D4-AB4D-32F5
TEST(BtDeviceNameTest, AcceptsSpacesAndPunctuation)
{
    const auto name = bt1058::BtDeviceName::create("Digi Radio v2-A.1");

    ASSERT_TRUE(name.has_value());
    EXPECT_EQ(name->text(), "Digi Radio v2-A.1");
}
