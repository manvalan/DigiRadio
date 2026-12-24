// uses-cert: stamp-file GOLD B208-7BF7-CCC7-F299
/// @file
/// Host tests of the per-board option "ESP32 I2S off".

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <fstream>
#include <iterator>
#include <span>
#include <utility>
#include <vector>

#include "dsp/board_option_constants.hpp"
#include "dsp/i2s_option.hpp"
#include "dsp/program_loader.hpp"
#include "dsp/register_span.hpp"
#include "dsp_test_constants.hpp"
#include "fakes.hpp"

namespace {

using Buffer = std::vector<std::uint8_t>;
using Stored = dsp::StoredEspI2s;

/// Passes when the stored answer resolves to this value and origin.
// uses-cert: stamp GOLD 46FA-78C5-15F0-A483
void expectSetting(const Stored& stored, dsp::Esp32I2s value,
                   dsp::OptionOrigin origin)
{
    const dsp::EspI2sSetting setting = dsp::resolveEspI2sSetting(stored);
    EXPECT_EQ(setting.value, value);
    EXPECT_EQ(setting.origin, origin);
}

/// The two bytes of a register value, high byte first.
// uses-cert: stamp GOLD 90FC-C3F2-216C-BF6B
Buffer registerBytes(std::uint16_t value)
{
    return {static_cast<std::uint8_t>(value >> dsp::kByteBits),
            static_cast<std::uint8_t>(value & dsp::kByteMask)};
}

/// The committed image of program v5.
// uses-cert: stamp GOLD A025-F2B5-1C63-49F8
Buffer committedImage()
{
    std::ifstream file{DSP_PROGRAM_V5_PATH, std::ios::binary};
    return {std::istreambuf_iterator<char>{file}, {}};
}

/// The result of the image check on these bytes.
// uses-cert: stamp GOLD 89F9-1580-2A86-CDDD
std::expected<void, dsp::DspError> checked(
    std::span<const std::uint8_t> bytes)
{
    const auto image = dsp::ProgramImage::parse(bytes);
    if (!image) {
        return std::unexpected(image.error());
    }
    return dsp::checkImageSetsSerialByte50(*image);
}

/// The register values the bus received for SERIAL_BYTE_5_0, in order.
// uses-cert: stamp GOLD 6102-365E-FED5-E8B0
std::vector<Buffer> serialByteWrites(const dsp::fakes::FakeAdauBus& bus)
{
    std::vector<Buffer> values;
    for (const auto& write : bus.writes()) {
        const auto at = dsp::registerOffset(write.address, write.data,
                                            dsp::test::kSerialByte50Address);
        if (at) {
            const auto first = write.data.begin() + *at;
            values.emplace_back(first, first + dsp::kRegisterBytes);
        }
    }
    return values;
}

/// Registers on a fake bus.
// uses-cert: stamp GOLD D171-5933-F95A-24ED
class VerifyI2sTest : public ::testing::Test {
protected:
    /// Verifies the option against a chip that holds this value.
    // uses-cert: stamp GOLD 899E-7739-BB95-9C20
    std::expected<void, dsp::DspError> verifyHolding(
        std::uint16_t value, dsp::Esp32I2s option)
    {
        bus_.serve(dsp::test::kSerialByte50Address, registerBytes(value));
        return dsp::verifyI2sApplied(registers_, option);
    }

    dsp::fakes::CallLog log_;
    dsp::fakes::FakeAdauBus bus_{log_};
    dsp::AdauRegisters registers_{bus_};
};

}  // namespace

/// The NVS names are the ones of the legacy firmware and fit the limit.
// uses-cert: stamp GOLD 95ED-B8C4-0900-924A
TEST(BoardOptionNames, AreTheLegacyOnes)
{
    EXPECT_EQ(dsp::kBoardNvsNamespace, dsp::test::kBoardNamespaceName);
    EXPECT_EQ(dsp::kEspI2sOffKey, dsp::test::kEspI2sOffKeyName);
    EXPECT_LE(dsp::kEspI2sOffKey.size(), dsp::test::kNvsNameLimit);
}

/// An option that was read is kept.
// uses-cert: stamp GOLD 38A3-8592-04E9-B237
TEST(ResolveEspI2sSetting, KeepsAReadValue)
{
    expectSetting(Stored{dsp::Esp32I2s::On}, dsp::Esp32I2s::On,
                  dsp::OptionOrigin::Read);
    expectSetting(Stored{dsp::Esp32I2s::Off}, dsp::Esp32I2s::Off,
                  dsp::OptionOrigin::Read);
}

/// No key: no clock is driven toward the ESP32.
// uses-cert: stamp GOLD 173A-3D48-7D96-2DE5
TEST(ResolveEspI2sSetting, AnAbsentOptionIsOff)
{
    expectSetting(Stored{std::nullopt}, dsp::Esp32I2s::Off,
                  dsp::OptionOrigin::Absent);
}

/// A failed read is Off too, and is not reported as a missing key.
// uses-cert: stamp GOLD 47FD-0DEE-4721-C79E
TEST(ResolveEspI2sSetting, AFailedReadIsOff)
{
    expectSetting(std::unexpected(dsp::DspError::BadArgument),
                  dsp::Esp32I2s::Off, dsp::OptionOrigin::ReadError);
}

/// The names of the value are those of the safe image endpoint.
// uses-cert: stamp GOLD 4521-8DDB-DF0D-1EEF
TEST(SettingNames, NameTheValue)
{
    EXPECT_EQ(dsp::toText(dsp::Esp32I2s::On), dsp::test::kOnName);
    EXPECT_EQ(dsp::toText(dsp::Esp32I2s::Off), dsp::test::kOffName);
}

/// Each origin has its own name.
// uses-cert: stamp GOLD 6B00-87C5-EF59-F0E7
TEST(SettingNames, NameTheOrigin)
{
    EXPECT_EQ(dsp::toText(dsp::OptionOrigin::Read), dsp::test::kReadName);
    EXPECT_EQ(dsp::toText(dsp::OptionOrigin::Absent), dsp::test::kAbsentName);
    EXPECT_EQ(dsp::toText(dsp::OptionOrigin::ReadError),
              dsp::test::kReadErrorName);
}

/// Off replaces SERIAL_BYTE_5_0 with the slave value.
// uses-cert: stamp GOLD 782C-B6C4-675E-7F08
TEST(I2sOverride, OffMakesOutputOneSlave)
{
    const auto replacement = dsp::i2sOverrideFor(dsp::Esp32I2s::Off);
    ASSERT_TRUE(replacement);
    EXPECT_EQ(replacement->address, dsp::test::kSerialByte50Address);
    EXPECT_EQ(replacement->value, dsp::test::kBoardSerialByte);
}

/// On keeps the value of the program.
// uses-cert: stamp GOLD DFEA-21D0-AA4A-D54A
TEST(I2sOverride, OnKeepsTheProgramValue)
{
    EXPECT_FALSE(dsp::i2sOverrideFor(dsp::Esp32I2s::On));
}

/// The offset is found only inside a register write.
// uses-cert: stamp GOLD A0D3-D6AF-86EA-F122
TEST(RegisterOffset, FindsOnlyRegistersOfTheWrite)
{
    const Buffer three(dsp::test::kThreeRegisters.size());
    const Buffer huge(dsp::test::kHugeWriteBytes);
    const auto target = dsp::test::kSerialByte50Address;
    EXPECT_EQ(dsp::registerOffset(dsp::test::kBeforeSerialByte, three, target),
              dsp::test::kSecondRegisterOffset);
    EXPECT_FALSE(dsp::registerOffset(dsp::test::kAfterSerialByte, three,
                                     target));
    EXPECT_FALSE(dsp::registerOffset(dsp::test::kProgramFirstAddress, huge,
                                     target));
}

/// A write that reaches 0xF214 counts, also when it starts before it.
// uses-cert: stamp GOLD CBA7-396D-D7E7-8D7E
TEST(SerialByteImageCheck, AcceptsAWriteThatCoversTheRegister)
{
    EXPECT_TRUE(checked(dsp::test::kImageCoveringSerialByte));
}

/// The loader would ignore the override of an image like these.
// uses-cert: stamp GOLD 3880-AF76-A6B4-8570
TEST(SerialByteImageCheck, RefusesAnImageThatNeverWritesTheRegister)
{
    for (const auto& outcome : {checked(dsp::test::kValidImage),
                                checked(dsp::test::kImageBeforeSerialByte),
                                checked(dsp::test::kImageAfterSerialByte)}) {
        ASSERT_FALSE(outcome);
        EXPECT_EQ(outcome.error(), dsp::DspError::BadImage);
    }
}

/// The committed program writes the register.
// uses-cert: stamp GOLD 77BF-F9EA-0505-8298
TEST(SerialByteImageCheck, AcceptsTheCommittedProgram)
{
    EXPECT_TRUE(checked(committedImage()));
}

/// Loaded with the Off override, the master value never reaches the chip.
// uses-cert: stamp GOLD FC8A-CB36-D175-E1F3
TEST_F(VerifyI2sTest, CommittedProgramNeverSendsTheMasterValueWhenOff)
{
    bus_.serve(dsp::test::kPllLockAddress,
               registerBytes(dsp::test::kPllLocked));
    bus_.serve(dsp::test::kCoreStatusAddress,
               registerBytes(dsp::test::kCoreRunning));
    const Buffer bytes = committedImage();
    const auto image = dsp::ProgramImage::parse(bytes);
    ASSERT_TRUE(image);
    dsp::fakes::FakeDelay delay{log_};
    dsp::ProgramLoader loader{bus_, delay};
    ASSERT_TRUE(
        loader.load(*image, {dsp::i2sOverrideFor(dsp::Esp32I2s::Off)}));
    const auto sent = serialByteWrites(bus_);
    ASSERT_FALSE(sent.empty());
    EXPECT_TRUE(std::ranges::all_of(sent, [](const Buffer& value) {
        return value == registerBytes(dsp::test::kBoardSerialByte);
    }));
    EXPECT_TRUE(dsp::verifyI2sApplied(registers_, dsp::Esp32I2s::Off));
}

/// Each option passes on exactly its own value.
// uses-cert: stamp GOLD 435B-5672-894C-E703
TEST_F(VerifyI2sTest, PassesOnTheExpectedValue)
{
    EXPECT_TRUE(verifyHolding(dsp::test::kBoardSerialByte,
                              dsp::Esp32I2s::Off));
    EXPECT_TRUE(verifyHolding(dsp::test::kExportSerialByte,
                              dsp::Esp32I2s::On));
}

/// The value of the other option is a mismatch.
// uses-cert: stamp GOLD 2FB7-CA3F-BB42-C90F
TEST_F(VerifyI2sTest, RefusesTheOtherValue)
{
    for (const auto& outcome :
         {verifyHolding(dsp::test::kExportSerialByte, dsp::Esp32I2s::Off),
          verifyHolding(dsp::test::kBoardSerialByte, dsp::Esp32I2s::On)}) {
        ASSERT_FALSE(outcome);
        EXPECT_EQ(outcome.error(), dsp::DspError::OptionMismatch);
    }
}

/// A silent chip proves nothing.
// uses-cert: stamp GOLD A873-88AC-5C42-E58B
TEST_F(VerifyI2sTest, RefusesASilentChip)
{
    for (const auto value :
         {dsp::test::kSilentLow, dsp::test::kSilentHigh}) {
        const auto outcome = verifyHolding(value, dsp::Esp32I2s::Off);
        ASSERT_FALSE(outcome);
        EXPECT_EQ(outcome.error(), dsp::DspError::Unhealthy);
    }
}

/// A bus failure keeps its own cause.
// uses-cert: stamp GOLD 2512-439E-8E53-A680
TEST_F(VerifyI2sTest, ReturnsTheBusError)
{
    bus_.failOnCall(dsp::test::kFirstCall);
    const auto outcome =
        verifyHolding(dsp::test::kBoardSerialByte, dsp::Esp32I2s::Off);
    ASSERT_FALSE(outcome);
    EXPECT_EQ(outcome.error(), dsp::DspError::Spi);
}

/// The view is enabled only when the setting resolves to On.
// uses-cert: stamp GOLD E3C0-46E2-B49A-58D8
TEST(EspI2sOptionView, EnabledOnlyWhenResolvedOn)
{
    dsp::fakes::FakeBoardOptions options;
    for (const auto& [stored, enabled] :
         {std::pair{Stored{dsp::Esp32I2s::On}, true},
          std::pair{Stored{dsp::Esp32I2s::Off}, false},
          std::pair{Stored{std::nullopt}, false},
          std::pair{Stored{std::unexpected(dsp::DspError::BadArgument)},
                    false}}) {
        options.answer(stored);
        const dsp::EspI2sOptionView view{options};
        const dsp::IEspI2sOption& port = view;
        EXPECT_EQ(port.enabled(), enabled);
    }
}

/// The option is read once: the view keeps reporting what the DSP got.
// uses-cert: stamp GOLD F0CC-D010-07FA-0DCE
TEST(EspI2sOptionView, ReadsTheOptionOnce)
{
    dsp::fakes::FakeBoardOptions options;
    options.answer(std::nullopt);
    const dsp::EspI2sOptionView view{options};
    options.answer(dsp::Esp32I2s::On);
    EXPECT_EQ(view.setting().origin, dsp::OptionOrigin::Absent);
    EXPECT_EQ(view.setting().origin, dsp::OptionOrigin::Absent);
    EXPECT_EQ(view.setting().value, dsp::Esp32I2s::Off);
    EXPECT_FALSE(view.enabled());
}
