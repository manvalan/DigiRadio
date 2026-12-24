// uses-cert: stamp-file GOLD B9FC-F31A-E726-0C03
/// @file
/// Values of the search of the speakers of the BT1058: the lines, as
/// measured on the modules V2.1.0 and V2.1.2, and the limits.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace bt1058 {

/// Key of the lines of a search, and of its last line.
constexpr char kKeyScan[] = "SCAN";

/// Value of the line that ends a search, and a list of pairings.
constexpr char kListEnd[] = "E";

/// What separates the fields of a line of a list.
constexpr char kListSeparator = ',';

/// Digits of an address as the module writes it.
constexpr std::size_t kBtMacDigits = 12;

/// Digits of one byte of an address.
constexpr std::size_t kBtDigitsPerByte = 2;

/// Base of those digits, and the digits in order.
constexpr int kHexBase = 16;
constexpr int kDecimalBase = 10;
constexpr char kHexDigits[] = "0123456789ABCDEF";

/// Weakest and strongest signal a line may tell, in dBm.
constexpr int kBtRssiMin = -127;
constexpr int kBtRssiMax = 20;

/// Start of the line that connects a speaker.
constexpr char kAtConnectPrefix[] = "AT+A2DPCONN=";

/// Starts and stops the search, as measured: no time is given to the
/// module, the radio stops it.
constexpr char kAtScanStart[] = "AT+SCAN=1\r\n";
constexpr char kAtScanStop[] = "AT+SCAN=0\r\n";

/// Time the radio listens beyond the seconds asked, in ms.
constexpr std::uint32_t kBtScanTailMs = 3000;

/// Most speakers a search keeps.
constexpr std::size_t kBtScanListMax = 16;

/// Lines of a connection and of its end. AT+A2DPAUDIO=1 answers ERROR on
/// V2.1.2 and the audio starts all the same.
constexpr char kAtDropA2dp[] = "AT+A2DPDISC\r\n";
constexpr char kAtAskA2dp[] = "AT+A2DPSTAT\r\n";
constexpr char kAtStartAudio[] = "AT+A2DPAUDIO=1\r\n";

/// Time between two questions of the A2DP state during an order, in ms.
constexpr std::uint32_t kBtProbePeriodMs = 1000;

/// Longest wait for standby before connecting, in ms.
constexpr std::uint32_t kBtIdleWaitMs = 5000;

/// Longest wait for the OK of AT+A2DPCONN, in ms.
constexpr std::uint32_t kBtConnectAnswerMs = 30000;

/// Longest wait for the audio once connected, in ms: the speaker is
/// connected all the same when it passes.
constexpr std::uint32_t kBtStreamWaitMs = 10000;

/// Lines of the unpairing. AT+PLIST alone lists the pairings, AT+PLIST=
/// with an address or an index removes one. AT+PLIST=0, which removes all,
/// is never sent.
constexpr char kAtDropAll[] = "AT+DSCA\r\n";
constexpr char kAtPairedList[] = "AT+PLIST\r\n";
constexpr char kAtUnpairPrefix[] = "AT+PLIST=";

/// Key of the lines of the list of pairings.
constexpr char kKeyPairedList[] = "PLIST";

/// The positions of a pairing that may be removed one by one.
constexpr int kBtPairedIndexMin = 1;
constexpr int kBtPairedIndexMax = 8;

/// While connected without audio, how often it is asked again and how many
/// times for each connection.
constexpr std::uint32_t kBtAudioKickPeriodMs = 3000;
constexpr std::uint32_t kBtAudioKicks = 5;

/// Lines of an order left without answer, one after the other, that end it.
constexpr std::uint32_t kBtJobSilences = 3;

/// Waits of the connections the radio makes by itself: after Ready, then
/// after each failure; no more after the last.
inline constexpr auto kBtAutoWaitsMs =
    std::to_array<std::uint32_t>({5000, 30000, 120000});

/// Time each of them is given, in ms.
constexpr std::uint32_t kBtAutoBudgetMs = 40000;

}  // namespace bt1058
