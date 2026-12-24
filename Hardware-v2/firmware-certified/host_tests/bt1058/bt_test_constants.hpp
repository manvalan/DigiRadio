// uses-cert: stamp-file GOLD F920-BDCD-BD51-29E0
/// @file
/// Values the BT1058 tests use.
#pragma once

#include <cstddef>
#include <cstdint>

namespace bt1058_test {

/// A2DP state "streaming" of the module.
constexpr std::uint32_t kStreamingState = 4;

/// A2DP state "connected" of the module.
constexpr std::uint32_t kConnectedState = 3;

/// Time at which the sequencer tests start, in ms.
constexpr std::uint32_t kStartMs = 1000;

/// Distance from the largest 32-bit time at which the wrap test starts.
constexpr std::uint32_t kWrapMarginMs = 50;

/// A number above every A2DP state of the module.
constexpr std::uint32_t kBeyondA2dpState = 6;

}  // namespace bt1058_test

namespace bt1058_test {

/// Period of the ticks of the session and service tests, in ms.
constexpr std::uint32_t kStepMs = 100;

/// Ticks enough for a whole reconciliation with its restart (20 s).
constexpr std::uint32_t kSettleSteps = 200;

/// Ticks far beyond every wait of the module (200 s).
constexpr std::uint32_t kManySteps = 2000;

/// Time into a stream at which an unrequested change arrives, in ms.
constexpr std::uint32_t kMidStreamMs = 5000;

/// Ticks of ten minutes of streaming.
constexpr std::uint32_t kTenMinutesSteps = 6000;

/// Queries of ten minutes of streaming, one every 30 s.
constexpr std::uint32_t kTenMinutesQueries = 20;

/// Bytes of noise larger than what one tick may read.
constexpr std::size_t kFloodBytes = 700;

}  // namespace bt1058_test

namespace bt1058_test {

/// Signal of the first speaker of the measured search, in dBm.
constexpr int kEdifierRssi = -57;

/// Length of a +SCAN line with the longest name of Bluetooth.
constexpr std::size_t kLongScanLine = 300;

/// A command budget far above the usual one, in ms.
constexpr std::uint32_t kSlowBudgetMs = 30000;

/// Seconds a test search asks, and when its listening ends, in ms.
constexpr std::uint32_t kInquiryS = 10;
constexpr std::uint32_t kInquiryEndMs = 13000;

/// Time a test connection is given, in ms.
constexpr std::uint32_t kConnectBudgetMs = 80000;

/// Orders of the test across two tasks.
constexpr std::uint32_t kRounds = 200;

/// Ticks that end before the first try of a connection by itself (3 s).
constexpr std::uint32_t kBeforeFirstTry = 30;

/// Ticks far past the three tries (600 s).
constexpr std::uint32_t kAllTriesSteps = 6000;

/// Tries of a connection by itself.
constexpr std::uint32_t kAutoTries = 3;

/// Ticks before a late DSP gives its clock (20 s).
constexpr std::uint32_t kDspLateSteps = 200;

}  // namespace bt1058_test

namespace bt1058_test {

/// Rates of the stream the tests tell, in Hz.
constexpr std::uint32_t kRate48k = 48000;
constexpr std::uint32_t kRate44k = 44100;

/// One line with a value not valid for each member of the format.
constexpr std::uint16_t kThreeLines = 3;

}  // namespace bt1058_test

namespace bt1058_test {

/// Instants of the changes of the speaker, in ms.
constexpr std::int64_t kHeardMs = 4000;
constexpr std::int64_t kLaterHeardMs = 9000;
constexpr std::int64_t kLastHeardMs = 12000;

/// An uptime past 49 days, beyond 32 bits, in ms.
constexpr std::int64_t kLongUptimeMs = 5000000000;

/// Publications of the race between the writer and a reader.
constexpr std::int64_t kRacePublications = 20000;

}  // namespace bt1058_test
