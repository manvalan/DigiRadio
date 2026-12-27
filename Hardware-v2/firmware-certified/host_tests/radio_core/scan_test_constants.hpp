// uses-cert: stamp-file GOLD B829-E415-95B3-3FA5
/// @file
/// Values of the scan tests.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "core/quantity.hpp"
#include "fake_radio_spi.hpp"

namespace radio_test {

/// FM_SEEK_START up with wrap, down without: opcode, ARG1, ARG2 (SEEKUP,
/// WRAP), ARG3, ANTCAP automatic.
constexpr std::array<std::uint8_t, 6> kSeekUpWrapBytes = {
    0x31, 0x00, 0x03, 0x00, 0x00, 0x00};
constexpr std::array<std::uint8_t, 6> kSeekDownHaltBytes = {
    0x31, 0x00, 0x00, 0x00, 0x00, 0x00};

/// FM_RSQ_STATUS with CANCEL, and with STCACK.
constexpr std::array<std::uint8_t, 2> kSeekCancelBytes = {0x32, 0x02};
constexpr std::array<std::uint8_t, 2> kSeekClearBytes = {0x32, 0x01};

/// Replies of a seek: STC pending; found on 98.00 MHz; band limit.
constexpr std::array<std::uint8_t, 13> kSeekPendingReply = {
    0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x48, 0x26, 0x00, 0x0A, 0x0B, 0x00};
constexpr std::array<std::uint8_t, 13> kSeekFoundReply = {
    0x00, 0x81, 0x00, 0x00, 0x00, 0x00, 0x01,
    0x48, 0x26, 0x00, 0x2D, 0x1E, 0x00};
constexpr std::array<std::uint8_t, 13> kSeekLimitReply = {
    0x00, 0x81, 0x00, 0x00, 0x00, 0x00, 0x80,
    0x1C, 0x2A, 0x00, 0x05, 0x02, 0x00};

/// The fake band: opcodes and places of FM_TUNE_FREQ, FM_SEEK_START and
/// FM_RSQ_STATUS.
constexpr std::uint8_t kBandTuneOp = 0x30;
constexpr std::uint8_t kBandSeekOp = 0x31;
constexpr std::uint8_t kBandRdsOp = 0x34;
constexpr std::uint8_t kBandRsqOp = 0x32;
constexpr std::uint8_t kBandCancelArg = 0x02;
constexpr std::size_t kBandTuneLowAt = 2;
constexpr std::size_t kBandTuneHighAt = 3;
constexpr std::size_t kBandSeekFlagsAt = 2;
constexpr std::uint8_t kBandUpFlag = 0x02;
constexpr std::uint8_t kBandWrapFlag = 0x01;
constexpr unsigned kBandByteBits = 8;

/// Its FM_RSQ_STATUS reply: status byte and places of the fields.
constexpr std::uint8_t kBandCts = 0x80;
constexpr std::uint8_t kBandCtsStc = 0x81;
constexpr std::size_t kBandReplyBytes = 13;
constexpr std::size_t kBandFlagsAt = 6;
constexpr std::size_t kBandFreqLowAt = 7;
constexpr std::size_t kBandFreqHighAt = 8;
constexpr std::size_t kBandRssiAt = 10;
constexpr std::size_t kBandSnrAt = 11;
constexpr std::uint8_t kBandValidBit = 0x01;
constexpr std::uint8_t kBandLimitFlag = 0x80;

/// Ends of the band in chip units, and a station's usual signal.
constexpr std::uint16_t kBandBottomUnits = 8750;
constexpr std::uint16_t kBandTopUnits = 10800;
constexpr std::uint8_t kBandStrongRssi = 45;
constexpr std::uint8_t kBandStrongSnr = 30;

/// Time enough for any operation of the tests, and a bound of its turns.
constexpr core::Delay<core::ms> kAmpleBudget{600000};
constexpr std::size_t kMostTurns = 5000;

/// Stations of the band, in chip units, and in kHz.
constexpr std::uint16_t kLowStation = 8920;
constexpr std::uint16_t kMidStation = 9500;
constexpr std::uint16_t kHighStation = 10450;
constexpr std::int32_t kLowStationKhz = 89200;
constexpr std::int32_t kMidStationKhz = 95000;
constexpr std::int32_t kHighStationKhz = 104500;

/// A station below kLowStation, in chip units and in kHz.
constexpr std::uint16_t kBottomStation = 8800;
constexpr std::int32_t kBottomStationKhz = 88000;

/// RDS of the middle station: its PS, a part of it, and a name nobody has.
constexpr std::string_view kMidName = "RadioUno";
constexpr std::string_view kMidPart = "uno";
constexpr std::string_view kAbsentName = "Nessuna";

/// RDS of the high station.
constexpr std::string_view kHighName = "RadioDue";

/// Stations the first scan puts on the air.
constexpr std::size_t kThreeStations = 3;

/// A channel next to kMidStation; signals; a spacing of separate stations.
constexpr std::uint16_t kMidNeighbour = 9510;
constexpr std::int32_t kMidNeighbourKhz = 95100;
constexpr std::uint8_t kWeakerSnr = 20;
constexpr std::uint8_t kTooLowSnr = 5;
constexpr std::size_t kApartUnits = 20;

/// The weakest station the FM list keeps, the thresholds of the seek, and
/// one step below each of them, in dBuV and dB.
constexpr std::uint8_t kListEdgeRssi = 17;
constexpr std::uint8_t kBelowEdgeRssi = 16;
constexpr std::uint8_t kListEdgeSnr = 10;
constexpr std::uint8_t kBelowEdgeSnr = 9;

/// A seek that needs more looks than its short budget allows.
constexpr std::size_t kSlowLooks = 100;
constexpr core::Delay<core::ms> kShortBudget{200};

/// The fake Band III: its ensembles, opcodes and reply layouts.
constexpr std::uint8_t kGoodFic = 90;
constexpr std::uint8_t kPoorFic = 20;
constexpr std::size_t kFewServices = 2;
constexpr std::size_t kFullServices = 32;
constexpr std::uint8_t kBandDabTuneOp = 0xB0;
constexpr std::uint8_t kBandDigradOp = 0xB2;
constexpr std::uint8_t kBandEventsOp = 0xB3;
constexpr std::uint8_t kBandListOp = 0x80;
constexpr std::uint8_t kBandEnsembleOp = 0xB4;
constexpr std::size_t kBandDabChannelAt = 2;
constexpr std::size_t kBandHeadBytes = 5;
constexpr std::size_t kBandDigradBytes = 13;
constexpr std::size_t kBandDigradFlagsAt = 1;
constexpr std::size_t kBandDigradRssiAt = 2;
constexpr std::size_t kBandDigradFicAt = 4;
constexpr std::size_t kBandDigradIndexAt = 12;
constexpr std::uint8_t kBandAcquired = 0x04;
constexpr std::size_t kBandListHead = 8;
constexpr std::size_t kBandListCountAt = 4;
constexpr std::size_t kBandServiceInfoAt = 4;
constexpr std::size_t kBandServiceCountAt = 5;
constexpr std::size_t kBandServiceLabelAt = 8;
constexpr std::size_t kBandServiceFixed = 24;
constexpr std::size_t kBandComponentBytes = 4;
constexpr std::size_t kBandLabelBytes = 16;

/// Info1 of a service record, bit 0 P/D (AN649 p. 421-422): "set to 0
/// for a program (audio) service and 1 for a data service".
constexpr std::uint8_t kBandAudioService = 0x00;
constexpr std::uint8_t kBandDataService = 0x01;

/// EId 0x5001 and a label of blanks.
constexpr std::array<std::uint8_t, 18> kBandEnsembleId = {0x01, 0x50};

/// Channels of the sweep tests, looks before a late list, and ensembles
/// that overfill the list of services.
constexpr std::uint8_t kFirstChannel = 3;
constexpr std::uint8_t kSecondChannel = 20;
constexpr std::size_t kLateList = 5;
constexpr std::uint8_t kManyEnsembles = 9;

/// Lists of the list tests: a first short one and the whole one, data
/// services among them, and looks for a list that never comes.
constexpr std::size_t kShortList = 2;
constexpr std::size_t kWholeList = 5;
constexpr std::size_t kDataServices = 1;
/// Services of a list without a component.
constexpr std::size_t kBareServices = 2;
constexpr std::size_t kNeverReady = 1000;
/// Looks of a list that changes at each one for longer than the wait.
constexpr std::size_t kRestlessLooks = 200;
/// R5: how long a list stays the same before it is taken, as required.
constexpr core::Delay<core::ms> kRequiredSettle{1000};

/// The label of the services of kSecondChannel starts with its letter.
constexpr std::string_view kSecondEnsembleName = "UUUU";

/// SET_PROPERTY of AUDIO_MUTE, and the values muted and unmuted.
constexpr std::uint8_t kBandSetPropertyOp = 0x13;
constexpr std::size_t kBandPropertyLowAt = 2;
constexpr std::size_t kBandPropertyHighAt = 3;
constexpr std::size_t kBandValueAt = 4;
constexpr std::uint8_t kBandMuteLow = 0x01;
constexpr std::uint8_t kBandMuteHigh = 0x03;
constexpr std::array<std::uint8_t, 2> kMutedThenUnmuted = {3, 0};

/// A name one byte too long.
constexpr std::string_view kTooLongName =
    "0123456789012345678901234567890123456789012345678";

/// Frequency of kSeekFoundReply.
constexpr std::int32_t kSeekFoundKhz = 98000;

}  // namespace radio_test
