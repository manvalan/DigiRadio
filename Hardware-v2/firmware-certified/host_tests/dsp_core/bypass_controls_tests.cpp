// uses-cert: stamp-file GOLD 52EE-B1A4-7E07-FBC7
/// @file
/// Host tests of the section switches of program v6.

#include <gtest/gtest.h>

#include "dsp/bypass_controls.hpp"
#include "dsp/cell_map_v6_program_bus_constants.hpp"
#include "strip_bench.hpp"

namespace {

using namespace dsp::test;
using dsp::mixer::BypassControls;
using dsp::mixer::BypassSection;
using dsp::mixer::SectionState;
namespace v6 = dsp::v6;

// uses-cert: stamp GOLD CF70-420C-670E-EBA6
class Bypass : public ::testing::Test {
protected:
    StripChip chip_;
    BypassControls controls_{chip_.safeload};
};

// uses-cert: stamp GOLD 81D8-70AA-86E6-EDF2
TEST_F(Bypass, BassActiveIsOneInItsCell)
{
    ASSERT_TRUE(controls_.set(BypassSection::Bass, SectionState::Active));
    const std::vector<Loaded> want{
        {dsp::addressOf(v6::kCellBypassBass), kWordSectionIn}};
    EXPECT_EQ(chip_.loaded(), want);
}

// uses-cert: stamp GOLD ED92-5162-5297-591C
TEST_F(Bypass, SpreadBypassedIsZeroInItsCell)
{
    ASSERT_TRUE(
        controls_.set(BypassSection::Spread, SectionState::Bypassed));
    const std::vector<Loaded> want{
        {dsp::addressOf(v6::kCellBypassSpread),
         v6::kShippedBypassSpread.value()}};
    EXPECT_EQ(chip_.loaded(), want);
}

// uses-cert: stamp GOLD E6F0-DAE1-8DC0-0ED3
TEST_F(Bypass, ABusErrorIsReturned)
{
    chip_.bus.failOnCall(1);
    EXPECT_FALSE(
        controls_.set(BypassSection::Bass, SectionState::Active));
}

}  // namespace
