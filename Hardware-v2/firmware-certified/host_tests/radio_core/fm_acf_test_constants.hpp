// uses-cert: stamp-file GOLD BFD2-83C2-5B8C-4BF1
/// @file
/// Values the tests of the FM soft mute, high cut and blend settings
/// expect, written by hand from AN649 Rev. 2.0 pp. 99-111 as quoted by
/// the research notes (1-obiettivo-ricerca.md, sections 3.1-3.3).
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace radio_test {

using AcfDbuv = core::Level<core::dBuV>;
using AcfDb = core::Level<core::dB>;
using AcfPercent = core::Ratio<core::percent>;
using AcfHz = core::Frequency<core::Hz>;
using AcfMs = core::Delay<core::ms>;

/// RSSI limits: the blend default 32/16 dBuV (0x2010), the edges of the
/// range -20..120 and one step past each edge.
constexpr AcfDbuv kRssiHigh{32};
constexpr AcfDbuv kRssiLow{16};
constexpr std::uint16_t kRssiCode = 0x2010;
constexpr AcfDbuv kRssiTop{120};
constexpr AcfDbuv kRssiBottom{-20};
constexpr AcfDbuv kRssiAboveTop{121};
constexpr AcfDbuv kRssiBelowBottom{-21};

/// SNR limits: the blend default 24/15 dB (0x180F), the edges of the
/// range -20..64, one step past each edge, and a negative XMIN (10 and
/// -20 dB: 0x0A and 0xEC in two's complement).
constexpr AcfDb kSnrHigh{24};
constexpr AcfDb kSnrLow{15};
constexpr std::uint16_t kSnrCode = 0x180F;
constexpr AcfDb kSnrTop{64};
constexpr AcfDb kSnrBottom{-20};
constexpr AcfDb kSnrAboveTop{65};
constexpr AcfDb kSnrBelowBottom{-21};
constexpr AcfDb kSnrSmall{10};
constexpr std::uint16_t kSnrNegativeCode = 0x0AEC;

/// Multipath limits: the default XMAX 45 % below XMIN 60 % (0x2D3C), the
/// edges of the range 0..255 and one step past the top.
constexpr AcfPercent kMultipathMax{45};
constexpr AcfPercent kMultipathMin{60};
constexpr std::uint16_t kMultipathCode = 0x2D3C;
constexpr AcfPercent kMultipathTop{255};
constexpr AcfPercent kMultipathBottom{0};
constexpr AcfPercent kMultipathAboveTop{256};

/// High cut frequencies: the default 20 kHz / 4 kHz (0xC828), the lowest
/// pair the status can report (1.1 kHz / 1 kHz, 0x0B0A), one below 1 kHz,
/// one off the 100 Hz grid and one past 20 kHz.
constexpr AcfHz kCutTop{20000};
constexpr AcfHz kCutLow{4000};
constexpr std::uint16_t kCutCode = 0xC828;
constexpr AcfHz kCutLowestTop{1100};
constexpr AcfHz kCutLowest{1000};
constexpr std::uint16_t kCutLowestCode = 0x0B0A;
constexpr AcfHz kCutBelowLowest{900};
constexpr AcfHz kCutOffGrid{4050};
constexpr AcfHz kCutAboveTop{20100};

/// Times: the defaults 16 ms and 4 s, the edges and one step past them.
constexpr AcfMs kAttack{16};
constexpr AcfMs kRelease{4000};
constexpr AcfMs kTimeLongest{65535};
constexpr AcfMs kTimeTooLong{65536};
constexpr AcfMs kTimeTooShort{15};
constexpr AcfMs kHighCutShortest{1};
constexpr AcfMs kTimeZero{0};

/// Soft mute attenuation: the default 0 to 8 dB (0x0008), the top of the
/// range 0..31 and one step past each edge.
constexpr AcfDb kAttenLeast{0};
constexpr AcfDb kAttenMost{8};
constexpr std::uint16_t kAttenCode = 0x0008;
constexpr AcfDb kAttenTop{31};
constexpr AcfDb kAttenAboveTop{32};
constexpr AcfDb kAttenBelowBottom{-1};
constexpr AcfDb kAttenAboveMost{9};

}  // namespace radio_test
