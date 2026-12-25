// uses-cert: stamp-file GOLD 8882-8DE8-71EE-8A4E
/// @file
/// Host tests of the change of equalizer curve on program v6.

#include <gtest/gtest.h>

#include <algorithm>

#include "dsp/curve_boost.hpp"
#include "dsp/eq_bank_constants.hpp"
#include "dsp/eq_bank_switch.hpp"
#include "dsp/eq_designer.hpp"
#include "dsp/eq_words.hpp"
#include "dsp/factory_presets.hpp"
#include "dsp/safeload.hpp"
#include "eq_bank_test_constants.hpp"
#include "scene_bench.hpp"
#include "strip_bench.hpp"

namespace {

using namespace dsp::test;
using dsp::DspError;
using dsp::EqCurve;
using dsp::FactoryPreset;
using dsp::factoryCurve;
using dsp::mixer::EqBank;
using dsp::mixer::EqBankSwitch;
using dsp::mixer::OpenInputCount;
namespace v6 = dsp::v6;

/// The cells of the coefficients of a bank, in the order they are written.
// uses-cert: stamp GOLD 00D9-AEAD-8A4B-EE1A
std::vector<std::uint16_t> cellsOf(
    const std::array<std::uint16_t, kBankStages>& bases)
{
    std::vector<std::uint16_t> cells;
    for (const std::uint16_t base : bases) {
        for (std::size_t slot = 0; slot < kStageCells; ++slot) {
            cells.push_back(static_cast<std::uint16_t>(base + slot));
        }
    }
    return cells;
}

/// The words of the ten stages of the curve, one after the other.
// uses-cert: stamp GOLD 96CC-696A-5420-BAED
std::vector<std::int32_t> stagesOf(const EqCurve& curve)
{
    std::vector<std::int32_t> words;
    for (const dsp::Biquad& filter : dsp::designCurve(curve)) {
        const auto stage = dsp::eqWords(filter).value();
        words.insert(words.end(), stage.begin(), stage.end());
    }
    return words;
}

/// What writing that curve into those cells loads.
// uses-cert: stamp GOLD 1FC9-F69C-CFBB-2A80
std::vector<Loaded> coefficientsOf(const EqCurve& curve,
    const std::array<std::uint16_t, kBankStages>& bases)
{
    const auto words = stagesOf(curve);
    std::vector<Loaded> loaded;
    for (const std::uint16_t cell : cellsOf(bases)) {
        loaded.push_back({cell, words[loaded.size()]});
    }
    return loaded;
}

/// The cells and curves the tests speak of.
// uses-cert: stamp GOLD C5C9-9FA6-3C4B-1C35
struct BankValues {
    const OpenInputCount one = OpenInputCount::make(1).value();
    const EqCurve mild = factoryCurve(FactoryPreset::Music);
    const EqCurve strong = factoryCurve(FactoryPreset::Rock);
    const std::uint16_t fadeA = dsp::addressOf(v6::kCellEqFadeALeft);
    const std::uint16_t fadeB = dsp::addressOf(v6::kCellEqFadeBLeft);
    const std::uint16_t room =
        dsp::addressOf(v6::kCellMixHeadroomRight);
};

/// The switch over the fake chip.
// uses-cert: stamp GOLD 50A9-B7FB-BA53-2725
struct BankBench {
    StripChip chip;
    dsp::fakes::FakeCoreProbe probe;
    dsp::mixer::InputStripWriter inputs{chip.safeload, chip.delay};
    EqBankSwitch banks{
        {chip.safeload, chip.bus, probe, chip.delay, inputs}};
};

// uses-cert: stamp GOLD 6E0E-5B4C-90A1-A5C0
class BankSwitch : public ::testing::Test {
protected:
    const BankValues values_;
    BankBench bench_;
    StripChip& chip_ = bench_.chip;
    EqBankSwitch& banks_ = bench_.banks;

    /// The loads made after the first `from`.
    // uses-cert: stamp GOLD 29BD-F0C6-C24C-55D3
    std::vector<Loaded> loadedSince(std::size_t from)
    {
        const auto all = chip_.loaded();
        return {all.begin() + static_cast<std::ptrdiff_t>(from), all.end()};
    }

    /// Where the first load of the cell is among all of them.
    // uses-cert: stamp GOLD A9BB-2413-E431-458C
    std::size_t firstLoadOf(std::uint16_t cell)
    {
        const auto all = chip_.loaded();
        const auto found = std::ranges::find(all, cell, &Loaded::cell);
        return static_cast<std::size_t>(found - all.begin());
    }

    /// The room that curve asks with one input open.
    // uses-cert: stamp GOLD 2DD0-7AA3-1936-3C86
    std::int32_t roomWordOf(const EqCurve& curve)
    {
        const auto room =
            dsp::mixer::headroomFor(values_.one, dsp::largestBoost(curve));
        return dsp::mixer::levelWord(room.value()).value().value();
    }

    /// Makes the bus fail on that transfer, counted from now.
    // uses-cert: stamp GOLD AA3F-C511-BF8A-7054
    void failAfter(std::size_t transfer)
    {
        chip_.bus.failOnCall(chip_.logged("bus.write")
            + chip_.logged("bus.read") + transfer);
    }

    /// Applies the curve with the bus failing on that transfer from now.
    // uses-cert: stamp GOLD 476A-22CF-05B1-67DB
    bool applyFailingAt(const EqCurve& curve, std::size_t transfer)
    {
        failAfter(transfer);
        return banks_.apply(curve, values_.one).has_value();
    }

    /// True when both fade cells of bank A are open and of B closed, as the
    /// image ships them.
    // uses-cert: stamp GOLD CF82-928C-1378-B9C7
    bool bankAAloneHeard()
    {
        return wordsOf(chip_.bus, values_.fadeA).back() == kWordPassing
            && wordsOf(chip_.bus, values_.fadeB).back() == kWordClosedGain;
    }
};

/// The gains of one step: bank A left and right, then bank B.
using FadeStep = std::array<std::int32_t, kFadeStepCells>;

/// The two gains of each channel add to one, within one step of the last
/// place of the word, over the closed gain of the image (-80 dB, not zero)
/// that the closed bank holds; neither passes closed or unity.
// uses-cert: stamp GOLD 03AD-2BB1-381F-9902
void expectSummedToOne(
    const std::array<std::int32_t, kFadeStepCells>& step)
{
    for (std::size_t channel = 0; channel < 2; ++channel) {
        EXPECT_NEAR(step[channel] + step[channel + 2],
                    kWordPassing + kWordClosedGain, 1);
        EXPECT_GE(std::min(step[channel], step[channel + 2]),
                  kWordClosedGain);
        EXPECT_LE(std::max(step[channel], step[channel + 2]), kWordPassing);
    }
}

/// The gains the image ships: bank A open, bank B closed.
constexpr FadeStep kShippedFades{
    kWordPassing, kWordPassing, kWordClosedGain, kWordClosedGain};

/// Takes a load into the fades and tells whether it was one of theirs.
// uses-cert: stamp GOLD BC60-3965-41C7-CCBE
bool take(FadeStep& held, const Loaded& loaded)
{
    const auto a = dsp::mixer::kEqBankFadeCells[0];
    const auto b = dsp::mixer::kEqBankFadeCells[1];
    const std::array cells{a.left, a.right, b.left, b.right};
    const auto found = std::ranges::find(cells, loaded.cell);
    if (found == cells.end()) {
        return false;
    }
    held.at(static_cast<std::size_t>(found - cells.begin())) = loaded.word;
    return true;
}

/// The fades after each whole step, of four loads in either order.
// uses-cert: stamp GOLD 90D7-1F70-A936-BAD1
std::vector<FadeStep> fadeSteps(const std::vector<Loaded>& loads)
{
    FadeStep held = kShippedFades;
    std::vector<FadeStep> steps;
    std::size_t taken = 0;
    for (const Loaded& loaded : loads) {
        if (take(held, loaded) && ++taken % kFadeStepCells == 0) {
            steps.push_back(held);
        }
    }
    return steps;
}

/// The larger of the two sums of a channel's banks.
// uses-cert: stamp GOLD 4908-032C-2D20-6102
std::int32_t sumOf(const FadeStep& held)
{
    const auto [aLeft, aRight, bLeft, bRight] = held;
    return std::max(aLeft + bLeft, aRight + bRight);
}

/// The largest sum the two banks of a channel held after any load.
// uses-cert: stamp GOLD 9FAD-4257-9104-F72D
std::int32_t loudestSum(const std::vector<Loaded>& loads)
{
    FadeStep held = kShippedFades;
    std::int32_t loudest = 0;
    for (const Loaded& loaded : loads) {
        take(held, loaded);
        loudest = std::max(loudest, sumOf(held));
    }
    return loudest;
}

// uses-cert: stamp GOLD D49C-B696-4BC5-D66B
TEST_F(BankSwitch, TheSilentBankIsWrittenThenTheFadesCross)
{
    ASSERT_TRUE(banks_.apply(values_.mild, values_.one));
    auto want = coefficientsOf(values_.mild, v6::kEqBBase);
    for (std::size_t step = 1; step <= kFadeSteps; ++step) {
        const auto rising = static_cast<std::int32_t>(kWordClosedGain
            + (kWordPassing - kWordClosedGain) * step / kFadeSteps);
        const std::int32_t falling =
            kWordPassing + kWordClosedGain - rising;
        const auto a = dsp::mixer::kEqBankFadeCells[0];
        const auto b = dsp::mixer::kEqBankFadeCells[1];
        want.insert(want.end(), {{a.left, falling}, {a.right, falling},
            {b.left, rising}, {b.right, rising}});
    }
    EXPECT_EQ(chip_.loaded(), want);
    EXPECT_EQ(banks_.sounding(), EqBank::B);
    EXPECT_EQ(chip_.logged(kLoggedStepWait), kWaitsOfOneChange);
}

/// Both ways of the cross.
// uses-cert: stamp GOLD B107-1583-44A1-0701
TEST_F(BankSwitch, TheTwoFadesAddToOneAtEveryStep)
{
    ASSERT_TRUE(banks_.apply(values_.mild, values_.one));
    ASSERT_TRUE(banks_.apply(values_.strong, values_.one));
    const auto steps = fadeSteps(chip_.loaded());
    ASSERT_EQ(steps.size(), 2 * kFadeSteps);
    for (const auto& step : steps) {
        expectSummedToOne(step);
    }
}

/// Between two cells of a step the sum only dips, also on the way back of a
/// failed cross: the gain that falls is written before the one that rises.
// uses-cert: stamp GOLD F18C-FEC8-F303-0BD6
TEST_F(BankSwitch, TheSumOfTheTwoBanksNeverExceedsOne)
{
    ASSERT_FALSE(applyFailingAt(values_.mild, kTransferMidBankFade));
    ASSERT_TRUE(banks_.settle());
    ASSERT_TRUE(banks_.apply(values_.strong, values_.one));
    EXPECT_LE(loudestSum(chip_.loaded()), kWordPassing + kWordClosedGain + 1);
}

/// The rising bank only rises to its arrival, the falling one only falls.
// uses-cert: stamp GOLD 1424-6AFD-BEB4-5266
TEST_F(BankSwitch, NoFadeStepPassesItsArrival)
{
    ASSERT_TRUE(banks_.apply(values_.mild, values_.one));
    const auto steps = fadeSteps(chip_.loaded());
    ASSERT_EQ(steps.size(), kFadeSteps);
    std::int32_t falling = kWordPassing;
    std::int32_t rising = kWordClosedGain;
    for (const auto& step : steps) {
        EXPECT_LE(step[0], falling);
        EXPECT_GE(step[2], rising);
        falling = step[0];
        rising = step[2];
    }
    EXPECT_EQ(falling, kWordClosedGain);
    EXPECT_EQ(rising, kWordPassing);
}

// uses-cert: stamp GOLD C82B-F5F7-C7D2-AB55
TEST_F(BankSwitch, NoCoefficientGoesToTheBankThatSounds)
{
    ASSERT_TRUE(banks_.apply(values_.mild, values_.one));
    const std::size_t before = chip_.loaded().size();
    ASSERT_TRUE(banks_.apply(values_.strong, values_.one));
    const auto sounding = cellsOf(v6::kEqBBase);
    for (const Loaded& loaded : loadedSince(before)) {
        EXPECT_EQ(std::ranges::count(sounding, loaded.cell), 0);
    }
}

// uses-cert: stamp GOLD D7C7-A9BD-62D1-EDC2
TEST_F(BankSwitch, TheBanksTakeTurns)
{
    ASSERT_TRUE(banks_.apply(values_.mild, values_.one));
    std::size_t before = chip_.loaded().size();
    ASSERT_TRUE(banks_.apply(values_.mild, values_.one));
    EXPECT_EQ(banks_.sounding(), EqBank::A);
    const auto want = coefficientsOf(values_.mild, v6::kEqABase);
    const auto second = loadedSince(before);
    ASSERT_EQ(second.size(), kBankCells + kFadeCells);
    EXPECT_TRUE(std::equal(want.begin(), want.end(), second.begin()));
    EXPECT_TRUE(bankAAloneHeard());
    before = chip_.loaded().size();
    ASSERT_TRUE(banks_.apply(values_.mild, values_.one));
    EXPECT_EQ(banks_.sounding(), EqBank::B);
}

// uses-cert: stamp GOLD 1421-B94D-C779-FBE8
TEST_F(BankSwitch, ACurveThatAsksMoreRoomTakesItBeforeTheFade)
{
    ASSERT_TRUE(banks_.apply(values_.strong, values_.one));
    EXPECT_EQ(wordsOf(chip_.bus, values_.room),
              std::vector<std::int32_t>{roomWordOf(values_.strong)});
    EXPECT_GE(firstLoadOf(values_.room), kBankCells);
    EXPECT_LT(firstLoadOf(values_.room), firstLoadOf(values_.fadeA));
    EXPECT_EQ(banks_.soundingBoost(), dsp::largestBoost(values_.strong));
}

// uses-cert: stamp GOLD 2E8C-77FE-0028-5CAD
TEST_F(BankSwitch, ACurveThatAsksLessRoomGivesItBackAfterTheFade)
{
    ASSERT_TRUE(banks_.apply(values_.strong, values_.one));
    const std::size_t before = chip_.loaded().size();
    ASSERT_TRUE(banks_.apply(values_.mild, values_.one));
    const auto second = loadedSince(before);
    ASSERT_GT(second.size(), kBankCells + kFadeCells);
    EXPECT_EQ(second[kBankCells].cell, values_.fadeB);
    EXPECT_EQ(second[kBankCells + kFadeCells],
              (Loaded{values_.room, kWordPassing}));
}

// uses-cert: stamp GOLD E728-7785-D4DC-C5F8
TEST_F(BankSwitch, AFailedCoefficientLeavesTheSoundingBankAlone)
{
    ASSERT_FALSE(applyFailingAt(values_.strong, kTransferMidCoefficients));
    EXPECT_TRUE(wordsOf(chip_.bus, values_.fadeA).empty());
    EXPECT_TRUE(wordsOf(chip_.bus, values_.fadeB).empty());
    EXPECT_TRUE(wordsOf(chip_.bus, values_.room).empty());
    EXPECT_EQ(banks_.sounding(), EqBank::A);
    const std::size_t transfers = chip_.log.size();
    EXPECT_TRUE(banks_.settle());
    EXPECT_EQ(chip_.log.size(), transfers);
}

// uses-cert: stamp GOLD C6C5-3302-D905-7348
TEST_F(BankSwitch, AStageThatDoesNotReadBackStopsBeforeTheFade)
{
    chip_.bus.corrupt(v6::kEqBBase[1]);
    EXPECT_EQ(banks_.apply(values_.mild, values_.one).error(),
              DspError::ReadbackMismatch);
    EXPECT_TRUE(wordsOf(chip_.bus, values_.fadeB).empty());
    EXPECT_EQ(banks_.sounding(), EqBank::A);
}

// uses-cert: stamp GOLD FD59-99FC-C08B-4BE0
TEST_F(BankSwitch, AStoppedCoreIsNotWritten)
{
    bench_.probe.stop();
    EXPECT_EQ(banks_.apply(values_.mild, values_.one).error(),
              DspError::CoreNotRunning);
    EXPECT_TRUE(chip_.log.empty());
}

// uses-cert: stamp GOLD 0006-A247-3B37-7EC1
TEST_F(BankSwitch, SettleBringsTheOldBankAndItsRoomBack)
{
    ASSERT_FALSE(applyFailingAt(values_.strong, kTransferMidBankFade));
    EXPECT_EQ(banks_.sounding(), EqBank::A);
    ASSERT_TRUE(banks_.settle());
    EXPECT_TRUE(bankAAloneHeard());
    EXPECT_EQ(wordsOf(chip_.bus, values_.room).back(), kWordPassing);
    EXPECT_EQ(banks_.soundingBoost().value(), kSceneNoBoost);
}

// uses-cert: stamp GOLD CDF2-250F-BC5E-8121
TEST_F(BankSwitch, AFailedSettleCanBeAskedAgain)
{
    ASSERT_FALSE(applyFailingAt(values_.mild, kTransferLastOfFade));
    failAfter(kTransferInBankSettle);
    ASSERT_FALSE(banks_.settle());
    ASSERT_TRUE(banks_.settle());
    EXPECT_TRUE(bankAAloneHeard());
    EXPECT_EQ(banks_.sounding(), EqBank::A);
}

// uses-cert: stamp GOLD C753-6A1E-7083-0E36
TEST_F(BankSwitch, AnotherChangeSettlesTheFailedOneFirst)
{
    ASSERT_FALSE(applyFailingAt(values_.mild, kTransferMidBankFade));
    const std::size_t before = chip_.loaded().size();
    ASSERT_TRUE(banks_.apply(values_.mild, values_.one));
    EXPECT_NE(loadedSince(before).front().cell, v6::kEqBBase[0]);
    EXPECT_EQ(banks_.sounding(), EqBank::B);
}

// uses-cert: stamp GOLD 1D48-49C0-59CA-90FE
TEST_F(BankSwitch, AfterADownloadBankASoundsAndNothingIsBoosted)
{
    ASSERT_TRUE(banks_.apply(values_.strong, values_.one));
    ASSERT_FALSE(applyFailingAt(values_.mild, kTransferMidBankFade));
    banks_.reset();
    EXPECT_EQ(banks_.sounding(), EqBank::A);
    EXPECT_EQ(banks_.soundingBoost().value(), kSceneNoBoost);
    const std::size_t transfers = chip_.log.size();
    EXPECT_TRUE(banks_.settle());
    EXPECT_EQ(chip_.log.size(), transfers);
}

}  // namespace
