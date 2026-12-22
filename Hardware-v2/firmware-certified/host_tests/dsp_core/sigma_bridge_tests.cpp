// uses-cert: stamp-file GOLD 4998-5B4C-1655-CA85
/// @file
/// Tests of the SigmaStudio+ bridge: policy and execution on a fake bus.

#include <gtest/gtest.h>

#include <algorithm>

#include "dsp/big_endian.hpp"
#include "dsp/sigma_bridge_core.hpp"
#include "dsp/sigma_parser.hpp"
#include "fakes.hpp"
#include "safeload_log.hpp"
#include "sigma_frames.hpp"
#include "sigma_test_constants.hpp"

namespace dsp::test {
namespace {

/// A bridge on fakes, driven by whole frames.
// uses-cert: stamp GOLD BB30-7101-365B-D6D4
struct BridgeRig {
    fakes::CallLog log;
    fakes::FakeAdauBus bus{log};
    fakes::FakeDelay delay{log};
    fakes::FakeAnalogPower power;
    ProgramOriginTracker origin;
    SigmaBridgeCore bridge{bus, delay, SigmaPolicy{power}, origin};
    BridgeScope scope = BridgeScope::Program;

    /// Parses one frame and executes it.
    // uses-cert: stamp GOLD 65FD-4141-03FB-3C4D
    std::expected<void, DspError> send(std::span<const std::uint8_t> frame)
    {
        SigmaFrameParser parser;
        EXPECT_TRUE(parser.feed(frame).has_value());
        return bridge.execute(parser.next().value(), scope);
    }

    /// The answer of the last request.
    // uses-cert: stamp GOLD C94F-E919-9808-DBD0
    Frame answer() const { return frameOf(bridge.response()); }

    /// True when the delay after a slow register was taken.
    // uses-cert: stamp GOLD 2B86-4283-15DF-D4FC
    bool waitedForSlowRegister() const
    {
        return std::ranges::count(log, kSigmaSlowWait) == 1;
    }
};

/// Expects the frame to be refused without any bus transfer.
// uses-cert: stamp GOLD 31E1-FE31-40DF-20DC
void expectKeptFromChip(
    BridgeRig& rig, const Frame& frame, DspError cause)
{
    EXPECT_EQ(rig.send(frame).error(), cause);
    EXPECT_TRUE(rig.log.empty());
    EXPECT_EQ(rig.origin.origin(), ProgramOrigin::Firmware);
}

// uses-cert: stamp GOLD E10C-146D-53EC-C7E0
TEST(SigmaBridgeCore, WritesABlockAsOneTransfer)
{
    BridgeRig rig;
    EXPECT_TRUE(rig.send(kSigmaWriteFrame).has_value());
    ASSERT_EQ(rig.bus.writes().size(), 1);
    EXPECT_EQ(rig.bus.writes().front().address, kSigmaDataAddress);
    EXPECT_EQ(rig.bus.writes().front().data, frameOf(kSigmaPayload));
    EXPECT_TRUE(rig.answer().empty());
    EXPECT_EQ(rig.origin.origin(), ProgramOrigin::Firmware);
}

// uses-cert: stamp GOLD 1812-748C-A1D6-5A91
TEST(SigmaBridgeCore, AnswersAReadInTheLegacyFormat)
{
    BridgeRig rig;
    rig.bus.serve(kSigmaDataAddress, frameOf(kUnityCellBytes));
    EXPECT_TRUE(rig.send(kSigmaReadFrame).has_value());
    EXPECT_EQ(rig.answer(), frameOf(kSigmaReadAnswer));
}

// uses-cert: stamp GOLD 84DD-D68F-93F9-7992
TEST(SigmaBridgeCore, AnswersAFailedReadWithAFailure)
{
    BridgeRig rig;
    rig.bus.failOnCall(1);
    EXPECT_EQ(rig.send(kSigmaReadFrame).error(), DspError::Spi);
    EXPECT_EQ(rig.answer(), frameOf(kSigmaReadRefusal));
}

// uses-cert: stamp GOLD 8BD2-0B1B-5E40-A1DC
TEST(SigmaBridgeCore, SendsASafeloadThroughTheSafeloadRegisters)
{
    BridgeRig rig;
    Frame frame = safeloadFrame(kSigmaDataAddress, kSigmaOneWord);
    std::ranges::copy(kUnityCellBytes, frame.begin() + kSigmaHeaderSize);
    EXPECT_TRUE(rig.send(frame).has_value());
    const std::vector<Loaded> loaded{{kSigmaDataAddress, kUnityCell}};
    EXPECT_EQ(loadedCells(rig.bus), loaded);
}

// uses-cert: stamp GOLD C865-3F74-0F62-594B
TEST(SigmaBridgeCore, SafeloadsMoreThanFiveWordsInGroups)
{
    BridgeRig rig;
    EXPECT_TRUE(
        rig.send(safeloadFrame(kSigmaDataAddress, kSigmaTwelveWords)));
    std::vector<std::uint32_t> targets;
    for (const auto& write : rig.bus.writes()) {
        if (write.address == kSafeloadTarget) {
            targets.push_back(readBigEndian(write.data));
        }
    }
    const std::vector<std::uint32_t> expected{kSigmaDataAddress,
        kSigmaDataAddress + kSigmaGroupWords,
        kSigmaDataAddress + kSigmaTwoGroupsWords};
    EXPECT_EQ(targets, expected);
}

// uses-cert: stamp GOLD 944F-3C4C-0AD4-8084
TEST(SigmaBridgeCore, SplitsALargeWriteIntoBlocks)
{
    BridgeRig rig;
    EXPECT_TRUE(
        rig.send(writeFrame(kSigmaDm1Address, kSigmaV5LargestBytes)));
    std::size_t sent = 0;
    for (const auto& write : rig.bus.writes()) {
        EXPECT_LE(write.data.size(), kBlockMaxBytes);
        EXPECT_EQ(write.address, kSigmaDm1Address + sent / kCellBytes);
        sent += write.data.size();
    }
    EXPECT_EQ(sent, kSigmaV5LargestBytes);
}

// uses-cert: stamp GOLD 0DF8-2531-5EB3-C0D8
TEST(SigmaBridgeCore, StopsAtTheFirstFailedBlock)
{
    BridgeRig rig;
    rig.bus.failOnCall(kSecondTransfer);
    EXPECT_EQ(
        rig.send(writeFrame(kSigmaDm1Address, kSigmaV5LargestBytes)).error(),
        DspError::Spi);
    EXPECT_EQ(rig.bus.writes().size(), kSecondTransfer);
}

// uses-cert: stamp GOLD BAAA-C414-597C-6510
TEST(SigmaBridgeCore, ReadsALargeRangeInBlocks)
{
    BridgeRig rig;
    EXPECT_TRUE(rig.send(readFrame(kSigmaDm1Address, kSigmaBlockAndWord)));
    EXPECT_EQ(rig.log.size(), kSecondTransfer);
    EXPECT_EQ(rig.bridge.response().size(),
        kSigmaHeaderSize + kSigmaBlockAndWord);
}

// uses-cert: stamp GOLD 754B-9D7D-8028-49F7
TEST(SigmaBridgeCore, GivesNoPartialDataWhenALaterBlockFails)
{
    BridgeRig rig;
    rig.bus.serve(kSigmaDm1Address, Frame(kSigmaOneBlock, kFullByte));
    rig.bus.failOnCall(kSecondTransfer);
    EXPECT_FALSE(rig.send(readFrame(kSigmaDm1Address, kSigmaBlockAndWord)));
    const auto data = rig.bridge.response().subspan(kSigmaHeaderSize);
    EXPECT_EQ(std::ranges::count(data, 0), kSigmaBlockAndWord);
}

// uses-cert: stamp GOLD 5DD2-73FC-9F68-105A
TEST(SigmaBridgeCore, SafeloadsOnlyDataMemory)
{
    BridgeRig rig;
    expectKeptFromChip(rig,
        safeloadFrame(kProgramFirstAddress, kSigmaOneWord),
        DspError::BadArgument);
    expectKeptFromChip(rig,
        safeloadFrame(kSoftResetAddress, kSigmaOneWord),
        DspError::BadArgument);
}

// uses-cert: stamp GOLD 8173-095A-D009-9581
TEST(SigmaBridgeCore, RefusesWritesOutsideTheZones)
{
    BridgeRig rig;
    const auto refused = DspError::BadArgument;
    expectKeptFromChip(
        rig, writeFrame(kSigmaHoleAddress, kSigmaOneWord), refused);
    expectKeptFromChip(
        rig, writeFrame(kSigmaBeyondProgram, kSigmaOneWord), refused);
    expectKeptFromChip(
        rig, writeFrame(kSigmaLastDataWord, kSigmaPayload.size()), refused);
    expectKeptFromChip(
        rig, writeFrame(kSigmaDataAddress, kSigmaTornWord), refused);
}

// uses-cert: stamp GOLD 6D2D-4A60-7634-1925
TEST(SigmaBridgeCore, RefusesAnotherChipSuchAsTheEeprom)
{
    BridgeRig rig;
    Frame frame = frameOf(kSigmaWriteFrame);
    frame[kSigmaWriteChipAt] = kSigmaOtherChip;
    expectKeptFromChip(rig, frame, DspError::BadArgument);
}

// uses-cert: stamp GOLD D04F-B69D-36E6-010C
TEST(SigmaBridgeCore, MarksAProgramMemoryWriteAsForeign)
{
    BridgeRig rig;
    rig.bus.failOnCall(1);
    EXPECT_FALSE(rig.send(writeFrame(kProgramFirstAddress, kSigmaOneWord)));
    EXPECT_EQ(rig.origin.origin(), ProgramOrigin::Foreign);
    EXPECT_TRUE(rig.send(kSigmaWriteFrame).has_value());
    EXPECT_EQ(rig.origin.origin(), ProgramOrigin::Foreign);
}

// uses-cert: stamp GOLD CF0E-4DD6-3A8F-A360
TEST(SigmaBridgeCore, MarksASoftResetAsForeignAndWaits)
{
    BridgeRig rig;
    EXPECT_TRUE(rig.send(writeFrame(kSoftResetAddress, 2)).has_value());
    EXPECT_EQ(rig.origin.origin(), ProgramOrigin::Foreign);
    EXPECT_TRUE(rig.waitedForSlowRegister());
}

// uses-cert: stamp GOLD AB5E-95A2-1CFA-7185
TEST(SigmaBridgeCore, WaitsAfterStartingTheCoreWithoutMarking)
{
    BridgeRig rig;
    EXPECT_TRUE(rig.send(writeFrame(kStartCoreAddress, 2)).has_value());
    EXPECT_EQ(rig.origin.origin(), ProgramOrigin::Firmware);
    EXPECT_TRUE(rig.waitedForSlowRegister());
}

// uses-cert: stamp GOLD 8F0E-F257-C34F-2E13
TEST(SigmaBridgeCore, TouchesNothingWhileNotPowered)
{
    BridgeRig rig;
    rig.power.switchOff();
    expectKeptFromChip(
        rig, frameOf(kSigmaWriteFrame), DspError::NotPowered);
    expectKeptFromChip(
        rig, writeFrame(kProgramFirstAddress, kSigmaOneWord),
        DspError::NotPowered);
    expectKeptFromChip(
        rig, frameOf(kSigmaReadFrame), DspError::NotPowered);
    EXPECT_EQ(rig.answer(), frameOf(kSigmaReadRefusal));
}

// uses-cert: stamp GOLD 2D0E-C5DE-2C61-AF8B
TEST(SigmaBridgeCore, ReadsOnlyInsideTheZones)
{
    BridgeRig rig;
    EXPECT_TRUE(
        rig.send(readFrame(kProgramFirstAddress, kSigmaOneWord)));
    rig.log.clear();
    expectKeptFromChip(rig,
        readFrame(kSigmaHoleAddress, kSigmaOneWord), DspError::BadArgument);
}

// uses-cert: stamp GOLD C551-700F-A05F-FB15
TEST(SigmaBridgeScope, ParametersWritesDataMemoryAndSafeload)
{
    BridgeRig rig;
    rig.scope = BridgeScope::Parameters;
    EXPECT_TRUE(rig.send(writeFrame(kSigmaDataAddress, kSigmaOneWord)));
    EXPECT_TRUE(rig.send(writeFrame(kSigmaDm1Address, kSigmaOneWord)));
    EXPECT_TRUE(rig.send(safeloadFrame(kSigmaDataAddress, kSigmaOneWord)));
}

// uses-cert: stamp GOLD B91B-869C-AD32-6E36
TEST(SigmaBridgeScope, ParametersNeverWritesProgramOrRegisters)
{
    BridgeRig rig;
    rig.scope = BridgeScope::Parameters;
    for (const auto address : {kProgramFirstAddress, kSoftResetAddress,
                               kStartCoreAddress, kSigmaMasterPinFirst}) {
        expectKeptFromChip(
            rig, writeFrame(address, kSigmaOneWord), DspError::BadArgument);
    }
}

// uses-cert: stamp GOLD 6868-6208-83D5-68EC
TEST(SigmaBridgeScope, ParametersReadsEveryZone)
{
    BridgeRig rig;
    rig.scope = BridgeScope::Parameters;
    EXPECT_TRUE(rig.send(readFrame(kProgramFirstAddress, kSigmaOneWord)));
    EXPECT_TRUE(rig.send(readFrame(kSigmaMasterPinFirst, 2)));
}

// uses-cert: stamp GOLD E43C-3D7E-D5CA-976C
TEST(SigmaBridgeScope, NoScopeWritesTheMasterPortPins)
{
    BridgeRig rig;
    for (const auto& frame : {
             writeFrame(kSigmaMasterPinFirst, 2),
             writeFrame(kSigmaMasterPinLast, 2),
             writeFrame(kSigmaBeforeMasterPins, kSigmaTwoRegisters)}) {
        expectKeptFromChip(rig, frame, DspError::BadArgument);
    }
    EXPECT_TRUE(rig.send(writeFrame(kSigmaBeforeMasterPins, 2)));
    EXPECT_TRUE(rig.send(writeFrame(kSigmaAfterMasterPins, 2)));
}

// uses-cert: stamp GOLD 85A8-78CB-DE49-976A
TEST(ProgramOriginTracker, FollowsForeignAndFirmwareLoads)
{
    ProgramOriginTracker tracker;
    EXPECT_EQ(tracker.origin(), ProgramOrigin::Firmware);
    tracker.markForeign();
    EXPECT_EQ(tracker.origin(), ProgramOrigin::Foreign);
    tracker.firmwareLoaded();
    EXPECT_EQ(tracker.origin(), ProgramOrigin::Firmware);
}

}  // namespace
}  // namespace dsp::test
