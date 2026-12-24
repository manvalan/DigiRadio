// uses-cert: stamp-file GOLD 1935-7966-77EB-92B7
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
// uses-cert: stamp GOLD 7A95-A982-FC3C-1481
struct BridgeRig {
    fakes::CallLog log;
    fakes::FakeAdauBus bus{log};
    fakes::FakeDelay delay{log};
    fakes::FakeAnalogPower power;
    ProgramOriginTracker origin;
    SigmaBridgeCore bridge{bus, delay, SigmaPolicy{power}, origin};
    BridgeScope scope = BridgeScope::Program;

    /// Parses one frame and executes it.
    // uses-cert: stamp GOLD E2AA-76AC-67DC-47AB
    std::expected<void, DspError> send(std::span<const std::uint8_t> frame)
    {
        SigmaFrameParser parser;
        EXPECT_TRUE(parser.feed(frame).has_value());
        return bridge.execute(parser.next().value(), scope);
    }

    /// The answer of the last request.
    // uses-cert: stamp GOLD 644C-DC86-2A1F-CC0C
    Frame answer() const { return frameOf(bridge.response()); }

    /// True when the delay after a slow register was taken.
    // uses-cert: stamp GOLD FB0F-A4BB-CB1F-56EB
    bool waitedForSlowRegister() const
    {
        return std::ranges::count(log, kSigmaSlowWait) == 1;
    }
};

/// Expects the frame to be refused without any bus transfer.
// uses-cert: stamp GOLD 1D2B-F694-6905-39D9
void expectKeptFromChip(
    BridgeRig& rig, const Frame& frame, DspError cause)
{
    EXPECT_EQ(rig.send(frame).error(), cause);
    EXPECT_TRUE(rig.log.empty());
    EXPECT_EQ(rig.origin.origin(), ProgramOrigin::Firmware);
}

// uses-cert: stamp GOLD 7B91-F68C-21F0-19E4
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

// uses-cert: stamp GOLD 1A96-54E0-2748-D770
TEST(SigmaBridgeCore, AnswersAReadInTheLegacyFormat)
{
    BridgeRig rig;
    rig.bus.serve(kSigmaDataAddress, frameOf(kUnityCellBytes));
    EXPECT_TRUE(rig.send(kSigmaReadFrame).has_value());
    EXPECT_EQ(rig.answer(), frameOf(kSigmaReadAnswer));
}

// uses-cert: stamp GOLD 659E-A35C-10BB-2E58
TEST(SigmaBridgeCore, AnswersAFailedReadWithAFailure)
{
    BridgeRig rig;
    rig.bus.failOnCall(1);
    EXPECT_EQ(rig.send(kSigmaReadFrame).error(), DspError::Spi);
    EXPECT_EQ(rig.answer(), frameOf(kSigmaReadRefusal));
}

// uses-cert: stamp GOLD 0BD9-1748-C229-DE27
TEST(SigmaBridgeCore, SendsASafeloadThroughTheSafeloadRegisters)
{
    BridgeRig rig;
    Frame frame = safeloadFrame(kSigmaDataAddress, kSigmaOneWord);
    std::ranges::copy(kUnityCellBytes, frame.begin() + kSigmaHeaderSize);
    EXPECT_TRUE(rig.send(frame).has_value());
    const std::vector<Loaded> loaded{{kSigmaDataAddress, kUnityCell}};
    EXPECT_EQ(loadedCells(rig.bus), loaded);
}

// uses-cert: stamp GOLD 2A64-A3D0-E730-11C3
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

// uses-cert: stamp GOLD 23BE-C0BF-A8D7-126B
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

// uses-cert: stamp GOLD D2BC-C8C3-4632-04F9
TEST(SigmaBridgeCore, StopsAtTheFirstFailedBlock)
{
    BridgeRig rig;
    rig.bus.failOnCall(kSecondTransfer);
    EXPECT_EQ(
        rig.send(writeFrame(kSigmaDm1Address, kSigmaV5LargestBytes)).error(),
        DspError::Spi);
    EXPECT_EQ(rig.bus.writes().size(), kSecondTransfer);
}

// uses-cert: stamp GOLD 2B66-5FAB-3212-F9BE
TEST(SigmaBridgeCore, ReadsALargeRangeInBlocks)
{
    BridgeRig rig;
    EXPECT_TRUE(rig.send(readFrame(kSigmaDm1Address, kSigmaBlockAndWord)));
    EXPECT_EQ(rig.log.size(), kSecondTransfer);
    EXPECT_EQ(rig.bridge.response().size(),
        kSigmaHeaderSize + kSigmaBlockAndWord);
}

// uses-cert: stamp GOLD 0121-6912-9391-D59B
TEST(SigmaBridgeCore, GivesNoPartialDataWhenALaterBlockFails)
{
    BridgeRig rig;
    rig.bus.serve(kSigmaDm1Address, Frame(kSigmaOneBlock, kFullByte));
    rig.bus.failOnCall(kSecondTransfer);
    EXPECT_FALSE(rig.send(readFrame(kSigmaDm1Address, kSigmaBlockAndWord)));
    const auto data = rig.bridge.response().subspan(kSigmaHeaderSize);
    EXPECT_EQ(std::ranges::count(data, 0), kSigmaBlockAndWord);
}

// uses-cert: stamp GOLD B38B-58C7-D214-72CD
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

// uses-cert: stamp GOLD FB06-8D3A-7D51-C6B8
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

// uses-cert: stamp GOLD 289C-B2BC-DB50-A655
TEST(SigmaBridgeCore, RefusesAnotherChipSuchAsTheEeprom)
{
    BridgeRig rig;
    Frame frame = frameOf(kSigmaWriteFrame);
    frame[kSigmaWriteChipAt] = kSigmaOtherChip;
    expectKeptFromChip(rig, frame, DspError::BadArgument);
}

// uses-cert: stamp GOLD 588D-2BF8-FE82-D9BF
TEST(SigmaBridgeCore, MarksAProgramMemoryWriteAsForeign)
{
    BridgeRig rig;
    rig.bus.failOnCall(1);
    EXPECT_FALSE(rig.send(writeFrame(kProgramFirstAddress, kSigmaOneWord)));
    EXPECT_EQ(rig.origin.origin(), ProgramOrigin::Foreign);
    EXPECT_TRUE(rig.send(kSigmaWriteFrame).has_value());
    EXPECT_EQ(rig.origin.origin(), ProgramOrigin::Foreign);
}

// uses-cert: stamp GOLD 10E0-CCA4-56CF-F3B7
TEST(SigmaBridgeCore, MarksASoftResetAsForeignAndWaits)
{
    BridgeRig rig;
    EXPECT_TRUE(rig.send(writeFrame(kSoftResetAddress, 2)).has_value());
    EXPECT_EQ(rig.origin.origin(), ProgramOrigin::Foreign);
    EXPECT_TRUE(rig.waitedForSlowRegister());
}

// uses-cert: stamp GOLD C058-DF5D-A828-BCF2
TEST(SigmaBridgeCore, WaitsAfterStartingTheCoreWithoutMarking)
{
    BridgeRig rig;
    EXPECT_TRUE(rig.send(writeFrame(kStartCoreAddress, 2)).has_value());
    EXPECT_EQ(rig.origin.origin(), ProgramOrigin::Firmware);
    EXPECT_TRUE(rig.waitedForSlowRegister());
}

// uses-cert: stamp GOLD D3DD-F156-77EE-5DBE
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

// uses-cert: stamp GOLD 196F-F09D-D284-F3DC
TEST(SigmaBridgeCore, ReadsOnlyInsideTheZones)
{
    BridgeRig rig;
    EXPECT_TRUE(
        rig.send(readFrame(kProgramFirstAddress, kSigmaOneWord)));
    rig.log.clear();
    expectKeptFromChip(rig,
        readFrame(kSigmaHoleAddress, kSigmaOneWord), DspError::BadArgument);
}

// uses-cert: stamp GOLD 559A-51A3-75B2-3FDF
TEST(SigmaBridgeScope, ParametersWritesDataMemoryAndSafeload)
{
    BridgeRig rig;
    rig.scope = BridgeScope::Parameters;
    EXPECT_TRUE(rig.send(writeFrame(kSigmaDataAddress, kSigmaOneWord)));
    EXPECT_TRUE(rig.send(writeFrame(kSigmaDm1Address, kSigmaOneWord)));
    EXPECT_TRUE(rig.send(safeloadFrame(kSigmaDataAddress, kSigmaOneWord)));
}

// uses-cert: stamp GOLD C31A-D677-4E0D-CD34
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

// uses-cert: stamp GOLD 6C1D-672E-3DBA-4E11
TEST(SigmaBridgeScope, ParametersReadsEveryZone)
{
    BridgeRig rig;
    rig.scope = BridgeScope::Parameters;
    EXPECT_TRUE(rig.send(readFrame(kProgramFirstAddress, kSigmaOneWord)));
    EXPECT_TRUE(rig.send(readFrame(kSigmaMasterPinFirst, 2)));
}

// uses-cert: stamp GOLD 21AD-4B43-1416-0A27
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

// uses-cert: stamp GOLD E1F9-8494-77F2-A1CE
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
