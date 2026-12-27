// uses-cert: stamp-file GOLD 5790-C97C-5FA2-A05A
/// @file
/// Host tests of the writer of the v6 input strips.

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdlib>

#include "dsp/cell_pair.hpp"
#include "strip_bench.hpp"

namespace {

using namespace dsp::test;
using dsp::MixerInput;
using dsp::MuteState;
using dsp::mixer::InputStripWriter;
namespace v6 = dsp::v6;

// uses-cert: stamp GOLD 737F-9EFA-2948-CC48
class InputStrips : public ::testing::Test {
protected:
    StripChip chip_;
    InputStripWriter writer_{chip_.safeload, chip_.delay};
    const dsp::StereoCells radio_ = dsp::mixer::kInputVolumeCells[0];
};

// uses-cert: stamp GOLD F1F5-8442-3870-7069
TEST_F(InputStrips, ClosedIsTheWordOfMinus80Db)
{
    EXPECT_EQ(wordAt(kStripClosed), kWordClosedGain);
    EXPECT_EQ(wordAt(kStripClosed), v6::kShippedInVolBluetoothLeft.value());
}

// uses-cert: stamp GOLD EA5F-E8F6-116F-B26B
TEST_F(InputStrips, ALevelIsSteppedOnBothCellsLeftThenRight)
{
    ASSERT_TRUE(writer_.level(MixerInput::Radio, stripGain(kStripUnity),
                              stripGain(kStripMinus6)));
    const std::vector<Loaded> want{
        {radio_.left, wordAt(kStripMinus3)},
        {radio_.right, wordAt(kStripMinus3)},
        {radio_.left, wordAt(kStripMinus6)},
        {radio_.right, wordAt(kStripMinus6)}};
    EXPECT_EQ(chip_.loaded(), want);
    EXPECT_EQ(chip_.bus.writes().size(), kCellsOfTwoPairs * kBusWritesOneCell);
}

// uses-cert: stamp GOLD C9BB-50EB-9529-6704
TEST_F(InputStrips, ALevelAlreadyThereIsWrittenOnce)
{
    ASSERT_TRUE(writer_.level(MixerInput::Radio, stripGain(kStripUnity),
                              stripGain(kStripUnity)));
    EXPECT_EQ(chip_.bus.writes().size(), 2 * kBusWritesOneCell);
}

// uses-cert: stamp GOLD D45C-A626-FC4F-48FF
TEST_F(InputStrips, ClosingAllTheWayNeverStepsMoreThanAllowed)
{
    ASSERT_TRUE(writer_.level(MixerInput::Radio, stripGain(kStripUnity),
                              stripGain(kStripClosed)));
    const auto words = wordsOf(chip_.bus, radio_.left);
    ASSERT_EQ(words.size(), kStepsClosedToUnity);
    EXPECT_EQ(words.back(), kWordClosedGain);
    EXPECT_TRUE(std::ranges::is_sorted(words, std::greater{}));
}

// uses-cert: stamp GOLD 3FFC-A538-2D7A-267B
TEST_F(InputStrips, TheFirstBusErrorEndsTheCommand)
{
    chip_.bus.failOnCall(1);
    const auto done = writer_.level(MixerInput::Radio,
        stripGain(kStripUnity), stripGain(kStripClosed));
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error().cause, dsp::DspError::Spi);
    EXPECT_EQ(chip_.bus.writes().size(), 1);
}

// uses-cert: stamp GOLD BC44-C493-3419-4FCA
TEST_F(InputStrips, AClosingMuteIsWaitedForAndGoesBeforeTheLevel)
{
    ASSERT_TRUE(writer_.write(MixerInput::Bluetooth,
        {stripGain(kStripUnity), MuteState::Passing},
        {stripGain(kStripUnity), MuteState::Muted}));
    const auto cells = dsp::mixer::kInputMuteCells[1];
    const auto loaded = chip_.loaded();
    ASSERT_EQ(loaded.size(), kCellsOfTwoPairs);
    EXPECT_EQ(loaded[0], (Loaded{cells.left, kWordMuted}));
    EXPECT_EQ(loaded[1], (Loaded{cells.right, kWordMuted}));
    EXPECT_EQ(chip_.logged(kLoggedMuteWait), 1);
}

// uses-cert: stamp GOLD DB63-5EA1-E234-A3AC
TEST_F(InputStrips, AnOpeningMuteGoesAfterTheLevel)
{
    ASSERT_TRUE(writer_.write(MixerInput::Esp32,
        {stripGain(kStripClosed), MuteState::Muted},
        {stripGain(kStripClosed), MuteState::Passing}));
    const auto cells = dsp::mixer::kInputMuteCells[2];
    EXPECT_EQ(chip_.loaded().back(), (Loaded{cells.right, kWordPassing}));
    EXPECT_EQ(chip_.logged(kLoggedMuteWait), 0);
}

// uses-cert: stamp GOLD 7D8C-CFDA-8069-36BD
TEST_F(InputStrips, TheHeadroomCellsAreNeighboursAndGoInOneSafeload)
{
    const auto room = dsp::mixer::Headroom::make(kStripMinus3).value();
    ASSERT_TRUE(writer_.headroom(room));
    EXPECT_EQ(chip_.bus.writes().size(), kBusWritesTwoCells);
    const std::vector<Loaded> want{
        {dsp::addressOf(v6::kCellMixHeadroomRight), wordAt(kStripMinus3)},
        {dsp::addressOf(v6::kCellMixHeadroomLeft), wordAt(kStripMinus3)}};
    EXPECT_EQ(chip_.loaded(), want);
}

}  // namespace
