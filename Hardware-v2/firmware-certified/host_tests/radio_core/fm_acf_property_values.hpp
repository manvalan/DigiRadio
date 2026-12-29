// uses-cert: stamp-file GOLD 7841-FA11-71FA-5FD1
/// @file
/// Identifiers and codes the FM soft mute, high cut and blend lists must
/// give, written by hand: the factory column of AN649 Rev. 2.0 pp. 99-111
/// as quoted by the research notes (1-obiettivo-ricerca.md sections
/// 3.1-3.3, ricerca/si4684-funzioni-elenco.md), and a marked profile
/// whose every value is different, to find a value in the wrong slot.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "fm_acf_test_constants.hpp"
#include "radio/fm_acf_settings.hpp"

namespace radio_test {

/// One property of the list: identifier and code.
// uses-cert: stamp GOLD F8CA-28D1-692E-CF5B
struct AcfRow {
    /// Identifier.
    std::uint16_t id;
    /// Code.
    std::uint16_t code;
};

/// Properties of the group: 4 soft mute, 12 high cut, 9 blend (AN649
/// has no 0x3701, 0x3705 or 0x3709).
constexpr std::size_t kAcfRows = 25;

/// The factory codes of AN649, in the order the plan sends them.
constexpr std::array<AcfRow, kAcfRows> kAcfFactoryRows = {{
    {0x3500, 0x0602}, {0x3501, 0x0008}, {0x3502, 16}, {0x3503, 4000},
    {0x3600, 0x0C06}, {0x3601, 0xC828}, {0x3602, 16}, {0x3603, 4000},
    {0x3604, 0x0903}, {0x3605, 0xC828}, {0x3606, 16}, {0x3607, 4000},
    {0x3608, 0x2D3C}, {0x3609, 0xC828}, {0x360A, 16}, {0x360B, 4000},
    {0x3700, 0x2010}, {0x3702, 16}, {0x3703, 4000},
    {0x3704, 0x180F}, {0x3706, 16}, {0x3707, 4000},
    {0x3708, 0x2D3C}, {0x370A, 16}, {0x370B, 4000},
}};

using AcfRssi = radio::AcfLimits<radio::AcfMetric::Rssi>;
using AcfSnr = radio::AcfLimits<radio::AcfMetric::Snr>;
using AcfMultipath = radio::AcfLimits<radio::AcfMetric::Multipath>;
using AcfMuteTimes = radio::AcfTimes<radio::AcfFeature::SoftMute>;
using AcfCutTimes = radio::AcfTimes<radio::AcfFeature::HighCut>;
using AcfBlendTimes = radio::AcfTimes<radio::AcfFeature::Blend>;

/// A profile with a different value in every slot.
constexpr radio::FmAcfProfile kAcfMarked{
    .softMute = {*AcfSnr::make(AcfDb{7}, AcfDb{1}),
                 *radio::SoftMuteDepth::make(AcfDb{1}, AcfDb{9}),
                 *AcfMuteTimes::make(AcfMs{17}, AcfMs{4001})},
    .highCut =
        {.rssi = {*AcfRssi::make(AcfDbuv{13}, AcfDbuv{5}),
                  *radio::HighCutRange::make(AcfHz{19000}, AcfHz{3000}),
                  *AcfCutTimes::make(AcfMs{2}, AcfMs{4002})},
         .snr = {*AcfSnr::make(AcfDb{10}, AcfDb{2}),
                 *radio::HighCutRange::make(AcfHz{18000}, AcfHz{2000}),
                 *AcfCutTimes::make(AcfMs{3}, AcfMs{4003})},
         .multipath = {*AcfMultipath::make(AcfPercent{40}, AcfPercent{61}),
                       *radio::HighCutRange::make(AcfHz{17000},
                                                  AcfHz{1000}),
                       *AcfCutTimes::make(AcfMs{4}, AcfMs{4004})}},
    .blend = {.rssi = {*AcfRssi::make(AcfDbuv{33}, AcfDbuv{14}),
                       *AcfBlendTimes::make(AcfMs{18}, AcfMs{4005})},
              .snr = {*AcfSnr::make(AcfDb{25}, AcfDb{13}),
                      *AcfBlendTimes::make(AcfMs{19}, AcfMs{4006})},
              .multipath = {*AcfMultipath::make(AcfPercent{44},
                                                AcfPercent{62}),
                            *AcfBlendTimes::make(AcfMs{20}, AcfMs{4007})}},
};

/// The codes of the marked profile, slot by slot.
constexpr std::array<AcfRow, kAcfRows> kAcfMarkedRows = {{
    {0x3500, 0x0701}, {0x3501, 0x0109}, {0x3502, 17}, {0x3503, 4001},
    {0x3600, 0x0D05}, {0x3601, 0xBE1E}, {0x3602, 2}, {0x3603, 4002},
    {0x3604, 0x0A02}, {0x3605, 0xB414}, {0x3606, 3}, {0x3607, 4003},
    {0x3608, 0x283D}, {0x3609, 0xAA0A}, {0x360A, 4}, {0x360B, 4004},
    {0x3700, 0x210E}, {0x3702, 18}, {0x3703, 4005},
    {0x3704, 0x190D}, {0x3706, 19}, {0x3707, 4006},
    {0x3708, 0x2C3E}, {0x370A, 20}, {0x370B, 4007},
}};

}  // namespace radio_test
