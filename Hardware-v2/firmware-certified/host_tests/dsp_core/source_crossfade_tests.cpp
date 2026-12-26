// uses-cert: stamp-file GOLD 0C9B-2412-742F-372A
/// @file
/// Host tests of the crossfade of the listened input of program v6.

#include <gtest/gtest.h>

#include <algorithm>

#include "dsp/safeload.hpp"
#include "dsp/source_crossfade.hpp"
#include "scene_bench.hpp"
#include "strip_bench.hpp"

namespace {

using namespace dsp::test;
using dsp::MixerInput;
using dsp::MuteState;
using dsp::mixer::SourceChange;
using dsp::mixer::SourceCrossfade;
namespace v6 = dsp::v6;

/// Where a gain comes from and where it goes, as words.
// uses-cert: stamp GOLD 7728-B30D-5ECA-76A0
struct WordWay {
    std::int32_t start;
    std::int32_t arrival;
};

/// The words go one way, from the start to the arrival, never outside.
// uses-cert: stamp GOLD 1BA5-D333-5F72-F444
void expectGoes(const std::vector<std::int32_t>& words, const WordWay& way)
{
    ASSERT_FALSE(words.empty());
    EXPECT_TRUE(way.start < way.arrival
        ? std::ranges::is_sorted(words)
        : std::ranges::is_sorted(words, std::greater{}));
    const auto [low, high] = std::minmax(way.start, way.arrival);
    EXPECT_GE(std::ranges::min(words), low);
    EXPECT_LE(std::ranges::max(words), high);
    EXPECT_EQ(words.back(), way.arrival);
}

// uses-cert: stamp GOLD C439-955D-DBD7-FB35
class Crossfade : public ::testing::Test {
protected:
    StripChip chip_;
    dsp::mixer::InputStripWriter inputs_{chip_.safeload, chip_.delay};
    SourceCrossfade crossfade_{inputs_};
    const dsp::StereoCells radio_ = dsp::mixer::kInputVolumeCells[0];
    const dsp::StereoCells phone_ = dsp::mixer::kInputVolumeCells[1];
    const std::uint16_t room_ =
        dsp::addressOf(v6::kCellMixHeadroomRight);
    const dsp::mixer::EqBoost flat_ = boostOf(kSceneNoBoost);

    /// The radio scene with the radio at that gain.
    // uses-cert: stamp GOLD 03F1-5A29-A405-A263
    static MixScene radioAt(core::Level<core::ddB> level)
    {
        return radioScene().withInput(
            MixerInput::Radio, {stripGain(level), MuteState::Passing});
    }

    /// The radio scene with the phone open too.
    // uses-cert: stamp GOLD 421F-351E-5B69-5701
    static MixScene bothOpen()
    {
        return radioScene().withInput(MixerInput::Bluetooth,
            {stripGain(kStripUnity), MuteState::Passing});
    }

    // uses-cert: stamp GOLD CDEE-2603-95D4-B2A7
    static SourceChange toPhone(core::Level<core::ddB> level)
    {
        return {MixerInput::Radio, MixerInput::Bluetooth, stripGain(level)};
    }

    /// The word the chip holds in the cell.
    // uses-cert: stamp GOLD 0D82-6335-A4CE-A2D4
    std::int32_t heldIn(std::uint16_t cell)
    {
        std::array<std::uint8_t, dsp::kCellBytes> bytes{};
        static_cast<void>(chip_.bus.read(cell, bytes));
        return dsp::cellValue(bytes);
    }

    /// The words the cell got after the first `from`.
    // uses-cert: stamp GOLD 393B-509C-78BE-506D
    std::vector<std::int32_t> wordsSince(std::uint16_t cell, std::size_t from)
    {
        const auto all = wordsOf(chip_.bus, cell);
        return {all.begin() + static_cast<std::ptrdiff_t>(from), all.end()};
    }

    /// Radio to phone at unity, with the bus failing on that transfer.
    // uses-cert: stamp GOLD 32BC-A9BB-1915-B46E
    bool fadeFailingAt(std::size_t transfer)
    {
        chip_.bus.failOnCall(transfer);
        return crossfade_
            .fade(radioScene(), toPhone(kStripUnity), flat_)
            .has_value();
    }
};

// uses-cert: stamp GOLD 2716-C772-1B9A-8159
TEST_F(Crossfade, RadioToPhoneIsThisSequenceOfCellsAndWords)
{
    ASSERT_TRUE(crossfade_.fade(
        radioAt(kStripQuiet), toPhone(kStripQuiet), flat_));
    std::vector<Loaded> want;
    for (std::int32_t step = 1; step <= kStepsQuietToClosed; ++step) {
        const std::int32_t moved = step * kStripLargestStep;
        const auto old = wordAt(core::Level<core::ddB>{
            kStripQuiet.value() - moved});
        const auto next = wordAt(core::Level<core::ddB>{
            kStripClosed.value() + moved});
        want.insert(want.end(), {{radio_.left, old}, {radio_.right, old},
            {phone_.left, next}, {phone_.right, next}});
    }
    EXPECT_EQ(chip_.loaded(), want);
}

// uses-cert: stamp GOLD 8B6D-A92A-4184-E3D8
TEST_F(Crossfade, AtUnityItTakes27StepsAndWaitsBetweenThem)
{
    ASSERT_TRUE(crossfade_.fade(
        radioScene(), toPhone(kStripUnity), flat_));
    const auto old = wordsOf(chip_.bus, radio_.left);
    const auto next = wordsOf(chip_.bus, phone_.left);
    ASSERT_EQ(old.size(), kStepsClosedToUnity);
    EXPECT_TRUE(std::ranges::is_sorted(old, std::greater{}));
    EXPECT_TRUE(std::ranges::is_sorted(next));
    EXPECT_EQ(old.back(), kWordClosedGain);
    EXPECT_EQ(next.back(), kWordPassing);
    EXPECT_EQ(chip_.bus.writes().size(),
              chip_.loaded().size() * kBusWritesOneCell);
    EXPECT_EQ(chip_.logged(kLoggedStepWait),
              chip_.loaded().size() + kStepsClosedToUnity - 1);
}

// uses-cert: stamp GOLD FB81-FF91-EB7A-00CD
TEST_F(Crossfade, NothingOutsideTheInputsIsWritten)
{
    ASSERT_TRUE(crossfade_.fade(
        radioScene(), toPhone(kStripUnity), flat_));
    for (const Loaded& loaded : chip_.loaded()) {
        EXPECT_TRUE(loaded.cell == radio_.left
                    || loaded.cell == radio_.right
                    || loaded.cell == phone_.left
                    || loaded.cell == phone_.right)
            << loaded.cell;
    }
}

// uses-cert: stamp GOLD 8B63-7EBB-2AB2-B3AF
TEST_F(Crossfade, MoreOpenInputsTakeTheirRoomBeforeTheRise)
{
    const SourceChange change{MixerInput::Esp32, MixerInput::Bluetooth,
                              stripGain(kStripUnity)};
    ASSERT_TRUE(crossfade_.fade(radioScene(), change, flat_));
    EXPECT_EQ(chip_.loaded().front(),
              (Loaded{room_, wordAt(kStripMinus3)}));
    EXPECT_EQ(wordsOf(chip_.bus, room_).size(), 1);
}

// uses-cert: stamp GOLD 58C2-FB63-DB6C-2271
TEST_F(Crossfade, FewerOpenInputsGiveTheRoomBackAfterTheFall)
{
    ASSERT_TRUE(
        crossfade_.fade(bothOpen(), toPhone(kStripUnity), flat_));
    const auto loaded = chip_.loaded();
    ASSERT_FALSE(loaded.empty());
    EXPECT_EQ(loaded.front().cell, radio_.left);
    EXPECT_EQ(wordsOf(chip_.bus, room_),
              std::vector<std::int32_t>{kWordPassing});
    EXPECT_EQ(loaded.back().word, kWordPassing);
}

// uses-cert: stamp GOLD F110-DCFB-2905-5D55
TEST_F(Crossfade, AMutedNewInputIsClosedThenUnmutedThenRaised)
{
    const auto playing = radioScene().withInput(MixerInput::Bluetooth,
        {stripGain(kStripUnity), MuteState::Muted});
    ASSERT_TRUE(
        crossfade_.fade(playing, toPhone(kStripUnity), flat_));
    const auto loaded = chip_.loaded();
    const auto mute = dsp::mixer::kInputMuteCells[1];
    ASSERT_GT(loaded.size(), kCellsOfTwoPairs);
    EXPECT_EQ(loaded[0], (Loaded{phone_.left, kWordClosedGain}));
    EXPECT_EQ(loaded[2], (Loaded{mute.left, kWordPassing}));
    EXPECT_EQ(loaded.back().word, kWordPassing);
}

/// A muted input holds a level of its own: it is closed before it is
/// opened, and its rise starts from closed, one step at a time.
// uses-cert: stamp GOLD 4255-F07C-E406-78D6
TEST_F(Crossfade, AMutedNewInputRisesFromClosedNotFromTheLevelItHeld)
{
    const auto playing = radioScene().withInput(MixerInput::Bluetooth,
        {stripGain(kStripQuiet), MuteState::Muted});
    ASSERT_TRUE(
        crossfade_.fade(playing, toPhone(kStripUnity), flat_));
    const auto rise = wordsOf(chip_.bus, phone_.left);
    ASSERT_EQ(rise.size(), kStepsClosedToUnity + 1);
    EXPECT_EQ(rise.front(), kWordClosedGain);
    EXPECT_LE(rise[1], wordAt(core::Level<core::ddB>{
        kStripClosed.value() + kStripLargestStep}));
    EXPECT_TRUE(std::ranges::is_sorted(rise));
    EXPECT_EQ(rise.back(), kWordPassing);
}

/// During a crossfade no input ever exceeds the level it is going to nor
/// its start, and neither turns back.
// uses-cert: stamp GOLD A68E-9D3D-076E-AC55
TEST_F(Crossfade, EachInputStaysBetweenItsStartAndItsArrival)
{
    const std::array levels{kStripQuiet, kStripMinus6, kStripUnity};
    for (const auto start : levels) {
        for (const auto arrival : levels) {
            const std::size_t old = wordsOf(chip_.bus, radio_.left).size();
            const std::size_t next = wordsOf(chip_.bus, phone_.left).size();
            ASSERT_TRUE(crossfade_.fade(
                radioAt(start), toPhone(arrival), flat_));
            expectGoes(wordsSince(radio_.left, old),
                       {wordAt(start), kWordClosedGain});
            expectGoes(wordsSince(phone_.left, next),
                       {kWordClosedGain, wordAt(arrival)});
        }
    }
}

// uses-cert: stamp GOLD CF63-D62E-B327-57B1
TEST_F(Crossfade, TheSameInputOnlyMovesItsGain)
{
    const SourceChange change{MixerInput::Radio, MixerInput::Radio,
                              stripGain(kStripMinus6)};
    ASSERT_TRUE(crossfade_.fade(radioScene(), change, flat_));
    EXPECT_EQ(chip_.loaded().size(), kCellsOfTwoPairs);
    EXPECT_EQ(heldIn(radio_.left), wordAt(kStripMinus6));
}

// uses-cert: stamp GOLD 275C-6637-D113-1C46
TEST_F(Crossfade, TheSceneAfterHasTheOldClosedAndTheNewOpen)
{
    const auto after = SourceCrossfade::sceneAfter(
        radioScene(), toPhone(kStripMinus6));
    EXPECT_EQ(after.input(MixerInput::Radio).level,
              dsp::mixer::kClosedChannel);
    EXPECT_EQ(after.input(MixerInput::Bluetooth).level,
              stripGain(kStripMinus6));
}

// uses-cert: stamp GOLD C593-5911-2E3B-6D7C
TEST_F(Crossfade, TheFirstBusErrorEndsTheFade)
{
    ASSERT_FALSE(fadeFailingAt(kTransferMidFade));
    EXPECT_EQ(chip_.bus.writes().size(), kTransferMidFade);
}

// uses-cert: stamp GOLD 3C94-D5F4-8393-B06D
TEST_F(Crossfade, SettleBringsTheOldSourceBack)
{
    ASSERT_FALSE(fadeFailingAt(kTransferMidFade));
    ASSERT_NE(heldIn(radio_.left), kWordPassing);
    ASSERT_TRUE(crossfade_.settle());
    EXPECT_EQ(heldIn(radio_.left), kWordPassing);
    EXPECT_EQ(heldIn(radio_.right), kWordPassing);
    EXPECT_EQ(heldIn(phone_.left), kWordClosedGain);
    EXPECT_EQ(heldIn(phone_.right), kWordClosedGain);
}

/// A repair has no step of its own: it moves like any change. It goes back
/// from the last step recorded, the one before the step that failed.
// uses-cert: stamp GOLD 2706-21A4-F699-84E8
TEST_F(Crossfade, TheRepairMovesInTheSameStepsAsAChange)
{
    ASSERT_FALSE(fadeFailingAt(kTransferLastOfUnityFade));
    const std::size_t before = wordsOf(chip_.bus, radio_.left).size();
    ASSERT_TRUE(crossfade_.settle());
    EXPECT_EQ(wordsOf(chip_.bus, radio_.left).size() - before,
              kStepsClosedToUnity - 1);
}

// uses-cert: stamp GOLD 0C0D-976E-6F3A-8BDD
TEST_F(Crossfade, SettleRestoresTheMuteAndTheRoom)
{
    const auto playing = radioScene().withInput(MixerInput::Bluetooth,
        {stripGain(kStripUnity), MuteState::Muted});
    chip_.bus.failOnCall(kTransferMidFade);
    ASSERT_FALSE(
        crossfade_.fade(playing, toPhone(kStripUnity), flat_));
    ASSERT_TRUE(crossfade_.settle());
    EXPECT_EQ(heldIn(dsp::mixer::kInputMuteCells[1].right), kWordMuted);
    EXPECT_EQ(heldIn(phone_.right), kWordPassing);
    EXPECT_EQ(heldIn(radio_.right), kWordPassing);
    EXPECT_EQ(heldIn(room_), kWordPassing);
}

// uses-cert: stamp GOLD 6D9B-82CF-C646-32E4
TEST_F(Crossfade, AFailedSettleCanBeRepeated)
{
    ASSERT_FALSE(fadeFailingAt(kTransferMidFade));
    chip_.bus.failOnCall(kTransferMidFade + kTransferInSettle);
    ASSERT_FALSE(crossfade_.settle());
    ASSERT_TRUE(crossfade_.settle());
    EXPECT_EQ(heldIn(radio_.left), kWordPassing);
    EXPECT_EQ(heldIn(phone_.left), kWordClosedGain);
}

// uses-cert: stamp GOLD BC17-4A5A-B1C0-C9C6
TEST_F(Crossfade, SettleWithNothingPendingWritesNothing)
{
    ASSERT_TRUE(crossfade_.settle());
    ASSERT_TRUE(crossfade_.fade(
        radioScene(), toPhone(kStripUnity), flat_));
    const auto writes = chip_.bus.writes().size();
    ASSERT_TRUE(crossfade_.settle());
    EXPECT_EQ(chip_.bus.writes().size(), writes);
}

// uses-cert: stamp GOLD 2B82-D36C-E0CB-3965
TEST_F(Crossfade, ANewFadeSettlesTheFailedOneFirst)
{
    ASSERT_FALSE(fadeFailingAt(kTransferMidFade));
    const SourceChange change{MixerInput::Radio, MixerInput::Esp32,
                              stripGain(kStripUnity)};
    ASSERT_TRUE(crossfade_.fade(radioScene(), change, flat_));
    EXPECT_EQ(heldIn(phone_.left), kWordClosedGain);
    EXPECT_EQ(heldIn(radio_.left), kWordClosedGain);
}

/// A failed change is remembered until it is brought back.
// uses-cert: stamp GOLD AD60-17A6-03D6-38C7
TEST_F(Crossfade, AFailedChangeIsPendingUntilSettled)
{
    EXPECT_FALSE(crossfade_.pending());
    ASSERT_FALSE(fadeFailingAt(kTransferMidFade));
    EXPECT_TRUE(crossfade_.pending());
    ASSERT_TRUE(crossfade_.settle());
    EXPECT_FALSE(crossfade_.pending());
}

/// After a download the course of the old program means nothing.
// uses-cert: stamp GOLD 0CED-32DC-69F5-4137
TEST_F(Crossfade, ResetForgetsTheFailedChange)
{
    ASSERT_FALSE(fadeFailingAt(kTransferMidFade));
    crossfade_.reset();
    const auto writes = chip_.bus.writes().size();
    ASSERT_TRUE(crossfade_.settle());
    EXPECT_EQ(chip_.bus.writes().size(), writes);
}

}  // namespace
