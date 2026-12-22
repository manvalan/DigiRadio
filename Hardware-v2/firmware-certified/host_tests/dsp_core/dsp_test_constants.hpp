// uses-cert: stamp-file GOLD C380-4EAA-2331-06E8
/// @file
/// Expected values of the ADAU1452 host tests, kept here so that the test
/// sources hold no number.
#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string_view>

namespace dsp::test {

/// Header bytes expected for a write to PLL_CTRL0 (0xF000).
constexpr std::uint8_t kWritePllFirst = 0x00;
constexpr std::uint8_t kPllHigh = 0xF0;
constexpr std::uint8_t kPllLow = 0x00;
constexpr std::uint16_t kPllCtrl0Address = 0xF000;

/// First byte of a read at chip address 0 (R/W bit set).
constexpr std::uint8_t kReadFirst = 0x01;

/// Address with every byte distinct, to catch a swapped byte order.
constexpr std::uint16_t kDistinctAddress = 0x1234;
constexpr std::uint8_t kDistinctHigh = 0x12;
constexpr std::uint8_t kDistinctLow = 0x34;

/// Extremes of the 16-bit address space.
constexpr std::uint16_t kLowestAddress = 0x0000;
constexpr std::uint16_t kHighestAddress = 0xFFFF;
constexpr std::uint8_t kFullByte = 0xFF;

/// Values from data sheet Rev. D, repeated as literals on purpose.
constexpr std::uint16_t kPllEnableAddress = 0xF003;
constexpr std::uint16_t kHibernateAddress = 0xF400;
constexpr std::uint16_t kStartCoreAddress = 0xF402;
constexpr std::uint16_t kCoreStatusAddress = 0xF405;
constexpr std::uint16_t kPanicFlagAddress = 0xF427;
constexpr std::uint16_t kPanicCodeAddress = 0xF428;
constexpr std::uint16_t kSoftResetAddress = 0xF890;
constexpr std::uint16_t kSerialByte50Address = 0xF214;
constexpr std::uint16_t kProgramFirstAddress = 0xC000;
constexpr std::uint16_t kProgramEndAddress = 0xE000;
constexpr std::uint16_t kSafeloadDataAddress = 0x6000;
constexpr std::uint16_t kSafeloadTargetAddress = 0x6005;
constexpr std::uint16_t kSafeloadCountAddress = 0x6006;
constexpr std::uint16_t kPllCtrl0PowerOn = 0x0060;
constexpr std::uint16_t kPllLockAddress = 0xF004;
constexpr std::uint16_t kPllLocked = 0x0001;
constexpr std::uint16_t kCoreRunning = 0x0001;
constexpr std::size_t kSafeloadWords = 5;
constexpr std::size_t kBlockMaxBytes = 4080;
constexpr std::size_t kHeaderSize = 3;

/// What a silent chip reads, and a value near the locked one.
constexpr std::uint16_t kSilentLow = 0x0000;
constexpr std::uint16_t kSilentHigh = 0xFFFF;
constexpr std::uint16_t kNearLocked = 0x0061;
constexpr std::uint16_t kOtherHealthy = 0x1234;


/// Safeload inputs: a parameter address and words that tell slots apart.
constexpr std::uint16_t kSafeloadParameter = 0x0123;
constexpr std::array<std::int32_t, 6> kSafeloadWords6{11, -12, 13, -14, 15, 16};
constexpr std::size_t kThreeWords = 3;

/// Cell values and their big-endian bytes.
constexpr std::int32_t kPositiveCell = 0x12345678;
constexpr std::array<std::uint8_t, 4> kPositiveCellBytes{
    0x12, 0x34, 0x56, 0x78};
constexpr std::int32_t kMinusOneCell = -1;
constexpr std::array<std::uint8_t, 4> kMinusOneCellBytes{
    0xFF, 0xFF, 0xFF, 0xFF};
constexpr std::int32_t kUnityCell = 0x01000000;
constexpr std::array<std::uint8_t, 4> kUnityCellBytes{0x01, 0x00, 0x00, 0x00};
/// Signed 8.24 words of SigmaStudio cells, repeated on purpose.
constexpr std::int32_t kOneFixed = 0x01000000;
constexpr std::int32_t kMinusOneFixed =
    static_cast<std::int32_t>(0xFF000000U);
constexpr std::int32_t kHalfFixed = 0x00800000;

/// Linear values and gains given to the conversions.
constexpr double kUnity = 1.0;
constexpr double kMinusUnity = -1.0;
constexpr double kUnityGainDb = 0.0;
constexpr double kHalfGainDb = -6.0206;
constexpr double kFarAboveRange = 200.0;
constexpr double kFarBelowRange = -200.0;
constexpr double kMaxAcceptedGainDb = 12.0;
constexpr double kAboveMaxGainDb = 12.01;
constexpr double kVeryLowGainDb = -200.0;

/// Values inside the range, for the round trip.
constexpr std::array<double, 5> kRoundTripValues{
    0.1, -0.3333, 3.981, 127.5, -128.0};

/// Accepted error of a converted gain, in LSB, and of a round trip.
constexpr std::int32_t kGainToleranceLsb = 4;
constexpr double kOneLsb = 0x1p-24;
/// Waits of the SPI-mode boot, in milliseconds (Table 27: lock 10.666 ms).
constexpr std::uint32_t kResetLowWaitMs = 10;
constexpr std::uint32_t kLockWaitMs = 11;
constexpr std::size_t kToggleWrites = 3;

/// A 16-bit value with distinct bytes, to catch a swapped byte order.
constexpr std::uint16_t kDistinctValue = 0xA55A;
constexpr std::uint8_t kDistinctValueHigh = 0xA5;
constexpr std::uint8_t kDistinctValueLow = 0x5A;

/// Ordinals of the bus call that a test makes fail.
constexpr std::size_t kFirstCall = 1;
constexpr std::size_t kSecondCall = 2;
constexpr std::size_t kThirdCall = 3;

/// A core status that is neither silent nor "running".
constexpr std::uint16_t kStoppedCore = 0x0002;
/// A small image: one write of PLL_CTRL0 and one delay.
constexpr auto kValidImage = std::to_array<std::uint8_t>({
    'A',  'D',  'S',  'P',  0x01, 0x00, 0x02,
    0x01, 0xF0, 0x00, 0x00, 0x02, 0x00, 0x60,
    0x02, 0x00, 0x00, 0x00, 0x02, 0x00, 0xFF,
});

/// What the two records of kValidImage hold.
constexpr std::size_t kValidRecords = 2;
constexpr std::uint16_t kValidDelayCount = 0x00FF;

/// One byte of kValidImage replaced to make it wrong.
// uses-cert: stamp GOLD FD0A-CBB6-CBAF-9244
struct Patch {
    /// Position of the byte.
    std::size_t offset;
    /// Wrong value put there.
    std::uint8_t value;
};

/// Bad magic, version, count (0, too few, too many), kind, length (zero,
/// too long), delay address and delay length.
constexpr auto kBadPatches = std::to_array<Patch>({
    {0, 'X'},   {3, 'X'},   {4, 0x02},  {6, 0x00},  {6, 0x01},
    {6, 0x03},  {5, 0x01},  {7, 0x00},  {7, 0x03},  {11, 0x00},
    {11, 0x04}, {16, 0x01}, {18, 0x01},
});

/// Bytes of an image before the records of a one-write image.
constexpr auto kOneRecordHead = std::to_array<std::uint8_t>(
    {'A', 'D', 'S', 'P', 0x01, 0x00, 0x01, 0x01});

/// One write given by its target address and its length in bytes.
// uses-cert: stamp GOLD E4A5-8755-52ED-7E7E
struct WriteCase {
    /// Target address.
    std::uint16_t address;
    /// Data bytes of the write.
    std::uint16_t bytes;
};

/// Writes at the edges of DM0, DM1, program memory and the registers.
constexpr auto kAllowedWrites = std::to_array<WriteCase>({
    {0x0000, 4}, {0x4FFF, 4}, {0x6000, 8}, {0xAFFF, 4},
    {0xC000, 4}, {0xDFFF, 4}, {0xF000, 2}, {0xFFFF, 2},
});

/// Writes outside every zone, across a zone end or not in whole words.
constexpr auto kRefusedWrites = std::to_array<WriteCase>({
    {0x5000, 4}, {0x4FFF, 8}, {0x5FFF, 4}, {0xB000, 4}, {0xAFFF, 8},
    {0xBFFF, 4}, {0xE000, 4}, {0xDFFF, 8}, {0xEFFF, 2}, {0xFFFF, 4},
    {0xC000, 2}, {0xF000, 1}, {0x0000, 0},
});

/// Content of the program v5 export: steps, and how many are delays.
constexpr std::size_t kV5Records = 61;
constexpr std::size_t kV5Delays = 4;

/// Wait the loader puts in place of the delay count of the export.
constexpr std::uint32_t kExportDelayMs = 11;

/// Block split: a memory write of two full blocks and two words, at DM1.
constexpr std::uint16_t kDm1Address = 0x6000;
constexpr std::size_t kLongMemoryBytes = 8168;
constexpr std::size_t kTailBytes = 8;
/// DM1 addresses of the second and third block (1020 words each).
constexpr std::uint16_t kSecondMemoryBlock = 0x63FC;
constexpr std::uint16_t kThirdMemoryBlock = 0x67F8;

/// A register write of one block and two registers, from 0xF000.
constexpr std::size_t kLongRegisterBytes = 4084;
constexpr std::size_t kRegisterTailBytes = 4;
/// Address of the second register block (2040 registers on).
constexpr std::uint16_t kSecondRegisterBlock = 0xF7F8;

/// Period of the byte pattern, prime to the block size.
constexpr std::size_t kPatternPeriod = 251;

/// The per-board replacement of micro-step 5.8 and the value it replaces.
constexpr std::uint16_t kExportSerialByte = 0x9000;
constexpr std::uint16_t kBoardSerialByte = 0x2400;

/// Register before kSerialByte50Address, to start a longer write there.
constexpr std::uint16_t kBeforeSerialByte = 0xF213;
/// Bytes of that write, three registers: before, replaced, after.
constexpr auto kThreeRegisters =
    std::to_array<std::uint8_t>({0x11, 0x22, 0x90, 0x00, 0x33, 0x44});
constexpr auto kPatchedRegisters =
    std::to_array<std::uint8_t>({0x11, 0x22, 0x24, 0x00, 0x33, 0x44});

/// One word of memory and one register value of an image.
constexpr auto kMemoryWord =
    std::to_array<std::uint8_t>({0x01, 0x02, 0x03, 0x04});
constexpr auto kExportSerialBytes =
    std::to_array<std::uint8_t>({0x90, 0x00});
constexpr auto kBoardSerialBytes = std::to_array<std::uint8_t>({0x24, 0x00});
constexpr auto kDelayCount = std::to_array<std::uint8_t>({0x00, 0xFF});

/// PLL values that must not pass: silent chip and a neighbour of the lock.
constexpr auto kBadPllValues =
    std::to_array<std::uint16_t>({kSilentLow, kSilentHigh, kNearLocked,
                                  kPllCtrl0PowerOn});
/// Cells of program v5 written by the audio controls, repeated on purpose.
constexpr std::uint16_t kSourceSelectCell = 1348;
constexpr std::uint16_t kSourceMuteLeftCell = 96;
constexpr std::uint16_t kSourceMuteRightCell = 93;
constexpr std::uint16_t kMasterVolLeftCell = 1198;
constexpr std::uint16_t kMasterVolRightCell = 1170;
constexpr std::uint16_t kLoudnessCell = 1210;

/// Volumes in dB given to the controls, and the step limit between writes.
constexpr double kStartDb = -6.0;
constexpr double kMidDb = -30.0;
constexpr double kFullDb = 0.0;
constexpr double kTopDb = 12.0;
constexpr double kAboveTopDb = 12.1;
constexpr double kFloorDb = -80.0;
constexpr double kBelowFloorDb = -100.0;
constexpr double kBetweenStepsDb = -10.0;
constexpr double kStepLimitDb = 3.0;

/// Ratio of one 3 dB step, with a margin for the rounding of the words.
constexpr double kStepRatioLimit = 1.4126;

/// The same near the floor, where a word has only a few thousand steps.
constexpr double kFloorStepRatioLimit = 1.414;

/// Words of the volume cells: 0 dB, the export default and silence.
constexpr std::int32_t kStartWord = 0x00804DCE;
constexpr std::int32_t kSilenceWord = 0;

/// Waits of the controls, in milliseconds.
constexpr std::uint32_t kSettleWaitMs = 1;
constexpr std::uint32_t kStepWaitMs = 20;
constexpr std::uint32_t kMuteWaitMs = 20;

/// Bus writes of a one-word safeload, and safeloads of one volume step.
constexpr std::size_t kWritesPerSafeload = 3;
constexpr std::size_t kSafeloadsPerStep = 3;
/// Steps from -6 dB to -30 dB.
constexpr std::size_t kStepsToMid = 8;

/// Index words of the sources, as README "Selection" gives them.
constexpr std::int32_t kRadioIndex = 0;
constexpr std::int32_t kBluetoothIndex = 1;
constexpr std::int32_t kBeepIndex = 2;
constexpr std::int32_t kEsp32Index = 3;

/// Bus call inside the second volume step: the right channel's trigger.
constexpr std::size_t kSecondStepRightTrigger = 15;

/// Bits of one byte on the wire.
constexpr unsigned kByteWidth = 8;

/// Wire bytes of kSafeloadParameter and of a word count of one.
constexpr std::array<std::uint8_t, 4> kParameterBytes{0x00, 0x00, 0x01, 0x23};
constexpr std::array<std::uint8_t, 4> kOneWordBytes{0x00, 0x00, 0x00, 0x01};

/// NVS names of the per-board option, as the legacy firmware wrote them
/// (board_v2::setEspI2sDisabled, safe image /api/board/esp-i2s).
constexpr std::string_view kBoardNamespaceName = "board";
constexpr std::string_view kEspI2sOffKeyName = "esp_i2s_off";
constexpr std::size_t kNvsNameLimit = 15;

/// Names that health and diag show: the tokens of the safe image endpoint,
/// and where the value came from.
constexpr std::string_view kOnName = "on";
constexpr std::string_view kOffName = "off";
constexpr std::string_view kReadName = "read";
constexpr std::string_view kAbsentName = "absent";
constexpr std::string_view kReadErrorName = "read_error";

/// Registers just after SERIAL_BYTE_5_0, and bytes of a long memory write.
constexpr std::uint16_t kAfterSerialByte = 0xF215;
constexpr std::size_t kHugeWriteBytes = 0xFFFF;

/// Offset of SERIAL_BYTE_5_0 in a write that starts one register before.
constexpr std::size_t kSecondRegisterOffset = 2;

/// Images with one write of two registers or one, around 0xF214.
constexpr auto kImageCoveringSerialByte = std::to_array<std::uint8_t>({
    'A',  'D',  'S',  'P',  0x01, 0x00, 0x01,
    0x01, 0xF2, 0x13, 0x00, 0x04, 0x11, 0x22, 0x90, 0x00,
});
constexpr auto kImageBeforeSerialByte = std::to_array<std::uint8_t>({
    'A',  'D',  'S',  'P',  0x01, 0x00, 0x01,
    0x01, 0xF2, 0x13, 0x00, 0x02, 0x90, 0x00,
});
constexpr auto kImageAfterSerialByte = std::to_array<std::uint8_t>({
    'A',  'D',  'S',  'P',  0x01, 0x00, 0x01,
    0x01, 0xF2, 0x15, 0x00, 0x02, 0x90, 0x00,
});

/// Bytes read back over the SPI adapter, and what the chip clocks out while
/// the header goes in (to be discarded).
constexpr std::array<std::uint8_t, 2> kAdapterData{0xA5, 0x5A};
constexpr std::array<std::uint8_t, 5> kAdapterReply{
    0xDE, 0xAD, 0xBE, 0xA5, 0x5A};
/// A reply one byte short of the header and kAdapterData.
constexpr std::array<std::uint8_t, 4> kShortReply{0xDE, 0xAD, 0xBE, 0xA5};
/// Value that shows a read buffer was left untouched.
constexpr std::uint8_t kUntouched = 0x77;

/// Clock readings around the switching on of the analog supply; the settle
/// time is repeated on purpose.
constexpr std::uint32_t kAnalogOnMs = 1000;
constexpr std::uint32_t kAnalogSettleWaitMs = 100;


/// Ticks of the DSP service: enough to show that nothing repeats.
constexpr std::uint32_t kManyTicks = 100;

/// Health tokens of the service states, repeated on purpose.
constexpr std::string_view kAnalogOffText = "analog_off";
constexpr std::string_view kBootingText = "booting";
constexpr std::string_view kLoadingText = "loading";
constexpr std::string_view kRunningText = "running";
constexpr std::string_view kFailedText = "failed";

/// Status reads that end a successful bring-up: PLL, core and serial port.
constexpr std::size_t kFinalStatusReads = 3;

/// Release calls when the first two fail.
constexpr std::size_t kReleaseAttempts = 3;

/// Master volume found on the chip, away from the export default.
constexpr double kChipDb = -20.0;

/// Cell words no working chip holds: a floating MISO line and +42 dB.
constexpr std::int32_t kFloatingWord = -1;
constexpr std::int32_t kHugeWord = 0x7FFFFFFF;

/// A word that is audible as nothing: -100 dB, under the floor.
constexpr std::int32_t kUnderFloorWord = 0x000000A8;

/// Bus reads before a volume ramp: left and right cell.
constexpr std::size_t kVolumeReads = 2;

/// Base cell of each EQ stage, from the export, repeated on purpose.
constexpr std::array<std::uint16_t, 10> kEqBases{
    919, 24766, 924, 24771, 929, 24776, 934, 24781, 939, 24786};

/// Shipped words of every stage, in memory order (B2, B1, B0, A2, A1), as
/// the export's FIXPT values give them.
constexpr std::array<std::array<std::uint32_t, 5>, 10> kEqShipped{{
    {0x00FF86CA, 0xFE00F26A, 0x00FF86CA, 0xFF00F232, 0x01FF0D5C},
    {0x00FC8F84, 0xFE03AF7E, 0x00FFCCDE, 0xFF03A39E, 0x01FC5082},
    {0x00F3EA68, 0xFE0C9410, 0x01001726, 0xFF0BFE72, 0x01F36BF0},
    {0x00DCFBD4, 0xFE297644, 0x00FEBB0C, 0xFF244920, 0x01D689BC},
    {0x00AA0356, 0xFE798920, 0x0100A4BA, 0xFF5557F0, 0x018676E0},
    {0x00692618, 0xFF318564, 0x01045734, 0xFF9282B4, 0x00CE7A9C},
    {0x00000000, 0x00000000, 0x01000000, 0x00000000, 0x00000000},
    {0x00000000, 0x00000000, 0x01000000, 0x00000000, 0x00000000},
    {0x00000000, 0x00000000, 0x01000000, 0x00000000, 0x00000000},
    {0x00000000, 0x00000000, 0x01000000, 0x00000000, 0x00000000},
}};

/// Sample rate and the reference peaking filter: 1 kHz, Q 1, +6 dB.
constexpr double kEqRateHz = 48000.0;
constexpr double kRefCenterHz = 1000.0;
constexpr double kRefQ = 1.0;
constexpr double kRefGainDb = 6.0;

/// That filter by the RBJ Audio EQ Cookbook "peakingEQ" formulas, computed
/// once outside the firmware: A = 10^(dB/40), w0 = 2 pi f0/Fs, alpha =
/// sin(w0)/(2 Q); b = {1 + alpha A, -2 cos w0, 1 - alpha A} / a0 and, in the
/// sign convention of the program, a1 = +2 cos w0 / a0 and
/// a2 = -(1 - alpha/A) / a0, with a0 = 1 + alpha/A.
constexpr double kRefB0 = 1.043953086990335;
constexpr double kRefB1 = -1.8953207239365961;
constexpr double kRefB2 = 0.8677222847598566;
constexpr double kRefA1 = 1.8953207239365961;
constexpr double kRefA2 = -0.9116753717501915;
constexpr double kEqTolerance = 1e-12;

/// The same filter as 8.24 words, in memory order (B2, B1, B0, A2, A1).
constexpr std::array<std::int32_t, 5> kRefWords{
    14557964, -31798205, 17514626, -15295375, 31798205};

/// Identity filter as 8.24 words, in memory order.
constexpr std::array<std::int32_t, 5> kIdentityWords{0, 0, 0x01000000, 0, 0};

/// A band given to EqBandSetting::make.
// uses-cert: stamp GOLD 306F-A7CF-CCF4-3647
struct BandCase {
    /// Centre frequency.
    double centerHz;
    /// Quality factor.
    double q;
    /// Gain.
    double gainDb;
};

/// Bands on the limits of every parameter.
constexpr auto kGoodBands = std::to_array<BandCase>({
    {20.0, 0.1, -12.0}, {20000.0, 10.0, 12.0}, {1000.0, 1.0, 0.0},
});

/// Not a number and infinity.
constexpr double kNan = std::numeric_limits<double>::quiet_NaN();
constexpr double kInf = std::numeric_limits<double>::infinity();

/// Bands with one parameter just outside its range, or not finite.
constexpr auto kBadBands = std::to_array<BandCase>({
    {19.9, 1.0, 0.0},    {20000.1, 1.0, 0.0}, {24000.0, 1.0, 0.0},
    {1000.0, 0.09, 0.0}, {1000.0, 10.1, 0.0}, {1000.0, 1.0, -12.1},
    {1000.0, 1.0, 12.1}, {kNan, 1.0, 0.0},    {1000.0, kNan, 0.0},
    {1000.0, 1.0, kNan}, {kInf, 1.0, 0.0},    {1000.0, kInf, 0.0},
    {1000.0, 1.0, kInf}, {1000.0, 1.0, -kInf},
});

/// A coefficient that does not fit in 8.24, either way.
constexpr double kTooBig = 200.0;

/// EQ stages: the count, the first free one and the locked one.
constexpr std::size_t kEqStages = 10;
constexpr std::size_t kLockedStage = 0;
constexpr std::size_t kFreeStage = 1;
constexpr std::size_t kLastStage = 9;

/// Bus writes of a five-word safeload: the words, the target and the count.
constexpr std::size_t kEqWrites = 7;
constexpr std::size_t kTargetWrite = 5;
constexpr std::size_t kCountWrite = 6;
constexpr std::int32_t kEqWordCount = 5;

/// SigmaStudio+ frames in the legacy layout, spelled out byte by byte.
/// Write of eight bytes to 0x0010.
constexpr std::array<std::uint8_t, 22> kSigmaWriteFrame{0x09, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x16, 0x00, 0x00, 0x00, 0x00, 0x08, 0x00, 0x10,
    0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18};
/// Payload of kSigmaWriteFrame.
constexpr std::array<std::uint8_t, 8> kSigmaPayload{
    0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18};
/// Read of four bytes at 0x0010.
constexpr std::array<std::uint8_t, 14> kSigmaReadFrame{0x0A, 0x00, 0x00,
    0x00, 0x0E, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x10, 0x00, 0x00};
/// Answer to kSigmaReadFrame holding the unity cell.
constexpr std::array<std::uint8_t, 18> kSigmaReadAnswer{0x0B, 0x00, 0x00,
    0x00, 0x12, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x10, 0x00, 0x00,
    0x01, 0x00, 0x00, 0x00};
/// Answer to kSigmaReadFrame when the read is refused or fails.
constexpr std::array<std::uint8_t, 18> kSigmaReadRefusal{0x0B, 0x00, 0x00,
    0x00, 0x12, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x10, 0x01, 0x00,
    0x00, 0x00, 0x00, 0x00};

/// Offsets of the fields a test changes in a frame.
constexpr std::size_t kSigmaSafeloadAt = 1;
constexpr std::size_t kSigmaWriteTotalAt = 3;
constexpr std::size_t kSigmaWriteChipAt = 7;
constexpr std::size_t kSigmaWriteLengthAt = 8;
constexpr std::size_t kSigmaWriteAddressAt = 12;
constexpr std::size_t kSigmaReadTotalAt = 1;
constexpr std::size_t kSigmaReadLengthAt = 6;
constexpr std::size_t kSigmaReadAddressAt = 10;
constexpr std::size_t kSigmaHeaderSize = 14;

/// A command byte the protocol does not have.
constexpr std::uint8_t kSigmaUnknownCommand = 0x0C;
/// A chip that is not the DSP.
constexpr std::uint8_t kSigmaOtherChip = 0x50;
/// Where one frame is cut to arrive in two chunks.
constexpr std::size_t kSigmaSplitAt = 9;
/// Data memory target of the safeload tests.
constexpr std::uint16_t kSigmaDataAddress = 0x0010;
/// Addresses no image zone holds.
constexpr std::uint16_t kSigmaHoleAddress = 0x5000;
constexpr std::uint16_t kSigmaBeyondProgram = 0xE000;
/// Last word of DM0: two words from here leave the zone.
constexpr std::uint16_t kSigmaLastDataWord = 0x4FFF;
/// Sizes of writes: one word, five words, six words, not a whole word.
constexpr std::size_t kSigmaOneWord = 4;
constexpr std::size_t kSigmaFiveWords = 20;
constexpr std::size_t kSigmaSixWords = 24;
constexpr std::size_t kSigmaTornWord = 6;
/// The largest block and one byte more.
constexpr std::size_t kSigmaOversize = 4081;
/// Enough bytes to overflow the parser in one chunk.
constexpr std::size_t kSigmaFlood = 20000;
/// Settle wait after a slow register, as logged by the fake delay.
constexpr std::string_view kSigmaSlowWait = "delay.wait 100";

/// Bytes of a write of four parameter cells.
constexpr std::size_t kFourCellBytes = 16;

}  // namespace dsp::test
