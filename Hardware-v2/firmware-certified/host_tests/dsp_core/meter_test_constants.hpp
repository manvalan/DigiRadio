// uses-cert: stamp-file GOLD 072B-954E-3929-8C6C
/// @file
/// Words and levels of the meter tests. Values only.
#pragma once

#include <chrono>
#include <cstdint>

#include "core/quantity.hpp"

namespace dsp::meter_test {

/// 1.0 in 8.24.
constexpr std::int32_t kFullScale = 1 << 24;
constexpr std::int32_t kHalfScale = 1 << 23;
constexpr std::int32_t kTenthScale = 1677722;
/// 20 log10(0.5) = -6.02 dB.
constexpr core::Level<core::ddBFS> kHalfScaleLevel{-60};
constexpr core::Level<core::ddBFS> kTenthScaleLevel{-200};
constexpr core::Level<core::ddBFS> kFloorLevel{-1200};
/// -128.0 in 8.24: 20 log10(128) = 42.1 dB.
constexpr core::Level<core::ddBFS> kWordLimitLevel{421};

}  // namespace dsp::meter_test

namespace dsp::meter_test {

constexpr std::uint8_t kTenReads = 10;
constexpr std::uint8_t kThreeReads = 3;
constexpr std::uint8_t kTooManyReads = 33;
constexpr std::chrono::microseconds kStep{100};
/// Words read in turn; their levels sort to -20.0, -6.0, 0.
constexpr std::int32_t kUnsortedWords[] = {kFullScale, kTenthScale,
    kHalfScale};
/// Ten words of one period: five at the floor, five at half scale.
constexpr std::int32_t kEvenWords[] = {0, kHalfScale, 0, kHalfScale, 0,
    kHalfScale, 0, kHalfScale, 0, kHalfScale};
/// The middle of the floor and of half scale.
constexpr core::Level<core::ddBFS> kEvenMedian{-630};

}  // namespace dsp::meter_test

namespace dsp::meter_test {

constexpr std::int32_t kRounds = 500;
constexpr std::chrono::milliseconds kAnswerWait{5000};
constexpr std::chrono::milliseconds kShortWait{5};

}  // namespace dsp::meter_test

namespace dsp::meter_test {

constexpr std::chrono::milliseconds kStart{1000};
constexpr std::chrono::milliseconds kAfter{600};
constexpr std::chrono::milliseconds kAlmost{599};

}  // namespace dsp::meter_test

namespace dsp::meter_test {

/// The S/PDIF transmitter registers and what the export v5 writes in them.
constexpr std::uint16_t kPowerEnable1 = 0xF051;
constexpr std::uint16_t kSpdifTxInput = 0xF1C0;
constexpr std::uint16_t kSpdifTxEnable = 0xF690;
constexpr std::uint16_t kTxPowered = 0x0004;
constexpr std::uint16_t kTxFromDsp = 0x0001;
constexpr std::uint16_t kTxOn = 0x0001;

}  // namespace dsp::meter_test
