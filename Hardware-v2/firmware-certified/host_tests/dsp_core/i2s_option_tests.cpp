// uses-cert: stamp-file GOLD 7CDD-3D9D-B5F6-D4DE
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
// uses-cert: stamp GOLD B354-C0BA-964E-F297
void expectSetting(const Stored& stored, dsp::Esp32I2s value,
                   dsp::OptionOrigin origin)
{
    const dsp::EspI2sSetting setting = dsp::resolveEspI2sSetting(stored);
    EXPECT_EQ(setting.value, value);
    EXPECT_EQ(setting.origin, origin);
}

/// The two bytes of a register value, high byte first.
// uses-cert: stamp GOLD CFF7-8E70-E045-3054
Buffer registerBytes(std::uint16_t value)
{
    return {static_cast<std::uint8_t>(value >> dsp::kByteBits),
            static_cast<std::uint8_t>(value & dsp::kByteMask)};
}

/// The committed image of program v5.
// uses-cert: stamp GOLD 1283-245F-41C1-FF91
Buffer committedImage()
{
    std::ifstream file{DSP_PROGRAM_V5_PATH, std::ios::binary};
    return {std::istreambuf_iterator<char>{file}, {}};
}

/// The result of the image check on these bytes.
// uses-cert: stamp GOLD A409-A304-EE09-90B9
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
// uses-cert: stamp GOLD 954C-E9D9-40A9-87CF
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
// uses-cert: stamp GOLD 0DD2-6BF2-1EBB-82B8
class VerifyI2sTest : public ::testing::Test {
protected:
    /// Verifies the option against a chip that holds this value.
    // uses-cert: stamp GOLD E781-C91A-377C-BB72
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
// uses-cert: stamp GOLD A95C-3C6F-D19C-5F86
TEST(BoardOptionNames, AreTheLegacyOnes)
{
    EXPECT_EQ(dsp::kBoardNvsNamespace, dsp::test::kBoardNamespaceName);
    EXPECT_EQ(dsp::kEspI2sOffKey, dsp::test::kEspI2sOffKeyName);
    EXPECT_LE(dsp::kEspI2sOffKey.size(), dsp::test::kNvsNameLimit);
}

/// An option that was read is kept.
// uses-cert: stamp GOLD 32F9-97D6-527B-FC13
TEST(ResolveEspI2sSetting, KeepsAReadValue)
{
    expectSetting(Stored{dsp::Esp32I2s::On}, dsp::Esp32I2s::On,
                  dsp::OptionOrigin::Read);
    expectSetting(Stored{dsp::Esp32I2s::Off}, dsp::Esp32I2s::Off,
                  dsp::OptionOrigin::Read);
}

/// No key: no clock is driven toward the ESP32.
// uses-cert: stamp GOLD AEA5-F140-674F-A50C
TEST(ResolveEspI2sSetting, AnAbsentOptionIsOff)
{
    expectSetting(Stored{std::nullopt}, dsp::Esp32I2s::Off,
                  dsp::OptionOrigin::Absent);
}

/// A failed read is Off too, and is not reported as a missing key.
// uses-cert: stamp GOLD 7D96-C748-49AA-5686
TEST(ResolveEspI2sSetting, AFailedReadIsOff)
{
    expectSetting(std::unexpected(dsp::DspError::BadArgument),
                  dsp::Esp32I2s::Off, dsp::OptionOrigin::ReadError);
}

/// The names of the value are those of the safe image endpoint.
// uses-cert: stamp GOLD D519-9910-4B17-CEE9
TEST(SettingNames, NameTheValue)
{
    EXPECT_EQ(dsp::toText(dsp::Esp32I2s::On), dsp::test::kOnName);
    EXPECT_EQ(dsp::toText(dsp::Esp32I2s::Off), dsp::test::kOffName);
}

/// Each origin has its own name.
// uses-cert: stamp GOLD 8EB3-13F8-B8C4-AD9D
TEST(SettingNames, NameTheOrigin)
{
    EXPECT_EQ(dsp::toText(dsp::OptionOrigin::Read), dsp::test::kReadName);
    EXPECT_EQ(dsp::toText(dsp::OptionOrigin::Absent), dsp::test::kAbsentName);
    EXPECT_EQ(dsp::toText(dsp::OptionOrigin::ReadError),
              dsp::test::kReadErrorName);
}

/// Off replaces SERIAL_BYTE_5_0 with the slave value.
// uses-cert: stamp GOLD 498D-C22A-EFD5-D675
TEST(I2sOverride, OffMakesOutputOneSlave)
{
    const auto replacement = dsp::i2sOverrideFor(dsp::Esp32I2s::Off);
    ASSERT_TRUE(replacement);
    EXPECT_EQ(replacement->address, dsp::test::kSerialByte50Address);
    EXPECT_EQ(replacement->value, dsp::test::kBoardSerialByte);
}

/// On keeps the value of the program.
// uses-cert: stamp GOLD 7C16-7EFA-02DB-1FD0
TEST(I2sOverride, OnKeepsTheProgramValue)
{
    EXPECT_FALSE(dsp::i2sOverrideFor(dsp::Esp32I2s::On));
}

/// The offset is found only inside a register write.
// uses-cert: stamp GOLD 3333-92D5-0420-92D0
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
// uses-cert: stamp GOLD DF05-328C-3B32-6814
TEST(SerialByteImageCheck, AcceptsAWriteThatCoversTheRegister)
{
    EXPECT_TRUE(checked(dsp::test::kImageCoveringSerialByte));
}

/// The loader would ignore the override of an image like these.
// uses-cert: stamp GOLD 3211-3F7B-A045-6E52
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
// uses-cert: stamp GOLD C884-29D8-8201-099F
TEST(SerialByteImageCheck, AcceptsTheCommittedProgram)
{
    EXPECT_TRUE(checked(committedImage()));
}

/// Loaded with the Off override, the master value never reaches the chip.
// uses-cert: stamp GOLD AFE0-1048-8344-B49A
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
// uses-cert: stamp GOLD 1CA0-0A1C-D117-2CF9
TEST_F(VerifyI2sTest, PassesOnTheExpectedValue)
{
    EXPECT_TRUE(verifyHolding(dsp::test::kBoardSerialByte,
                              dsp::Esp32I2s::Off));
    EXPECT_TRUE(verifyHolding(dsp::test::kExportSerialByte,
                              dsp::Esp32I2s::On));
}

/// The value of the other option is a mismatch.
// uses-cert: stamp GOLD 522F-5106-C64D-91A2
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
// uses-cert: stamp GOLD EDBE-83BA-EB44-F04F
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
// uses-cert: stamp GOLD 7739-1E64-5904-9CCA
TEST_F(VerifyI2sTest, ReturnsTheBusError)
{
    bus_.failOnCall(dsp::test::kFirstCall);
    const auto outcome =
        verifyHolding(dsp::test::kBoardSerialByte, dsp::Esp32I2s::Off);
    ASSERT_FALSE(outcome);
    EXPECT_EQ(outcome.error(), dsp::DspError::Spi);
}

/// The view is enabled only when the setting resolves to On.
// uses-cert: stamp GOLD 861D-6C84-F7EA-0B14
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
// uses-cert: stamp GOLD F9DB-C710-DEE6-DFFE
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
