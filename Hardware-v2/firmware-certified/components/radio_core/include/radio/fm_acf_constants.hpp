// uses-cert: stamp-file GOLD C946-928A-23C4-1D1A
/// @file
/// Profiles of the FM soft mute, high cut and blend. Only constants.
#pragma once

#include "core/quantity.hpp"
#include "radio/fm_acf_settings.hpp"

namespace radio {

namespace acf_factory {

using Rssi = AcfLimits<AcfMetric::Rssi>;
using Snr = AcfLimits<AcfMetric::Snr>;
using Multipath = AcfLimits<AcfMetric::Multipath>;
using Dbuv = core::Level<core::dBuV>;
using Percent = core::Ratio<core::percent>;
using Ms = core::Delay<core::ms>;

/// Attack 16 ms and release 4 s, the default of every function.
constexpr Ms kAttack{16};
constexpr Ms kRelease{4000};

/// High cut from 20 kHz down to 4 kHz, the default of every metric.
constexpr HighCutRange kCutoff =
    *HighCutRange::make(Hertz{20000}, Hertz{4000});

/// Multipath limits of high cut and blend, XMAX 45 % below XMIN 60 %.
constexpr Multipath kMultipath = *Multipath::make(Percent{45}, Percent{60});

}  // namespace acf_factory

/// The chip defaults of AN649 Rev. 2.0 pp. 99-111 (research notes,
/// 1-obiettivo-ricerca.md sections 3.1-3.3): soft mute SNR 6/2 dB, 0 to
/// 8 dB; high cut RSSI 12/6 dBuV, SNR 9/3 dB, multipath 45/60 %, 20 to
/// 4 kHz; blend RSSI 32/16 dBuV, SNR 24/15 dB, multipath 45/60 %; every
/// attack 16 ms, every release 4 s. The golden test checks that they
/// give back the factory codes (0x0602, 0x0008, 0x0C06, 0xC828 ...).
constexpr FmAcfProfile kFmAcfFactory{
    .softMute = {*acf_factory::Snr::make(Decibel{6}, Decibel{2}),
                 *SoftMuteDepth::make(Decibel{0}, Decibel{8}),
                 *AcfTimes<AcfFeature::SoftMute>::make(acf_factory::kAttack,
                                                       acf_factory::kRelease)},
    .highCut =
        {.rssi = {*acf_factory::Rssi::make(acf_factory::Dbuv{12},
                                           acf_factory::Dbuv{6}),
                  acf_factory::kCutoff,
                  *AcfTimes<AcfFeature::HighCut>::make(
                      acf_factory::kAttack, acf_factory::kRelease)},
         .snr = {*acf_factory::Snr::make(Decibel{9}, Decibel{3}),
                 acf_factory::kCutoff,
                 *AcfTimes<AcfFeature::HighCut>::make(
                     acf_factory::kAttack, acf_factory::kRelease)},
         .multipath = {acf_factory::kMultipath, acf_factory::kCutoff,
                       *AcfTimes<AcfFeature::HighCut>::make(
                           acf_factory::kAttack, acf_factory::kRelease)}},
    .blend =
        {.rssi = {*acf_factory::Rssi::make(acf_factory::Dbuv{32},
                                           acf_factory::Dbuv{16}),
                  *AcfTimes<AcfFeature::Blend>::make(
                      acf_factory::kAttack, acf_factory::kRelease)},
         .snr = {*acf_factory::Snr::make(Decibel{24}, Decibel{15}),
                 *AcfTimes<AcfFeature::Blend>::make(acf_factory::kAttack,
                                                    acf_factory::kRelease)},
         .multipath = {acf_factory::kMultipath,
                       *AcfTimes<AcfFeature::Blend>::make(
                           acf_factory::kAttack, acf_factory::kRelease)}},
};

}  // namespace radio
