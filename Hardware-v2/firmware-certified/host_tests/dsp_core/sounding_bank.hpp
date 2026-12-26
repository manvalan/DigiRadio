// uses-cert: stamp-file GOLD D66F-BF13-60CA-ADCC
/// @file
/// Reads the equalizer of program v6 where it is heard: in the bank that
/// sounds.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "dsp/cell_map_v6_constants.hpp"
#include "dsp/cell_read.hpp"
#include "dsp/eq_bank_switch.hpp"
#include "dsp/eq_designer.hpp"
#include "dsp/eq_words.hpp"
#include "dsp/factory_presets.hpp"
#include "eq_bank_test_constants.hpp"
#include "fakes.hpp"

namespace dsp::test {

/// The first cell of that stage in the bank that sounds.
// uses-cert: stamp GOLD B433-13E9-F32A-C2AB
inline std::uint16_t soundingBase(const mixer::EqBankSwitch& banks,
                                  std::size_t stage)
{
    return banks.sounding() == mixer::EqBank::A ? v6::kEqABase.at(stage)
                                                : v6::kEqBBase.at(stage);
}

/// The words that stage of the sounding bank holds on the chip.
// uses-cert: stamp GOLD 98B8-BB83-F890-4D6C
inline std::vector<std::int32_t> heard(fakes::FakeAdauBus& bus,
    const mixer::EqBankSwitch& banks, std::size_t stage)
{
    std::vector<std::int32_t> words;
    std::uint16_t cell = soundingBase(banks, stage);
    for (std::size_t slot = 0; slot < kStageCells; ++slot) {
        words.push_back(readCellWord(bus, cell++).value());
    }
    return words;
}

/// The words of that stage when nothing is wanted of it: the band of the
/// neutral curve, which changes nothing.
// uses-cert: stamp GOLD 5E2C-53A0-4F8F-16C8
inline std::vector<std::int32_t> flat(std::size_t stage)
{
    const auto curve = factoryCurve(FactoryPreset::Neutral);
    const auto words = eqWords(designCurve(curve).at(stage)).value();
    return {words.begin(), words.end()};
}

}  // namespace dsp::test
