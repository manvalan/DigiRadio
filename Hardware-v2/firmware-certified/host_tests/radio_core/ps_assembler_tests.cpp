// uses-cert: stamp-file GOLD 01CA-0749-2A32-5A8D
/// @file
/// Host tests of the programme service name; vectors of the legacy tests.

#include <gtest/gtest.h>

#include "radio/ps_assembler.hpp"
#include "rds_station.hpp"

namespace {

using radio_test::feedPs;

/// The published name, or "-".
// uses-cert: stamp GOLD 20E8-2544-BF3A-46A5
std::string_view shown(const std::optional<radio::PsName>& name)
{
    return name ? name->view() : std::string_view("-");
}

/// Feeds a name twice, as the confirmation needs.
// uses-cert: stamp GOLD F67F-97D3-3A88-011E
void feedTwice(radio::PsAssembler& ps, std::string_view name,
               std::uint8_t errors = 0)
{
    feedPs(ps, name, errors);
    feedPs(ps, name, errors);
}

}  // namespace

/// Nothing after one pass, the name after two.
// uses-cert: stamp GOLD 4C37-633B-CFAE-23BC
TEST(PsAssembler, PublishesAfterTwoPasses)
{
    radio::PsAssembler ps;
    feedPs(ps, "RADIO101");
    EXPECT_EQ(shown(ps.name()), "-");
    feedPs(ps, "RADIO101");
    EXPECT_EQ(shown(ps.name()), "RADIO101");
}

/// Three segments are not a name.
// uses-cert: stamp GOLD 5398-490B-4D5D-ED90
TEST(PsAssembler, NeedsEverySegment)
{
    radio::PsAssembler ps;
    for (int pass = 0; pass < 2; ++pass) {
        ps.apply(radio_test::psGroup("RADIO101", 0));
        ps.apply(radio_test::psGroup("RADIO101", 1));
        ps.apply(radio_test::psGroup("RADIO101", 2));
    }
    EXPECT_EQ(shown(ps.name()), "-");
}

/// A scrolling name never mixes; the old one stays meanwhile.
// uses-cert: stamp GOLD D51D-3E6E-E715-0F95
TEST(PsAssembler, ScrollingNamesDoNotMix)
{
    radio::PsAssembler ps;
    feedTwice(ps, "RADIO 1 ");
    feedPs(ps, "  NEWS  ");
    EXPECT_EQ(shown(ps.name()), "RADIO 1");
    feedPs(ps, "  NEWS  ");
    EXPECT_EQ(shown(ps.name()), "  NEWS");
}

/// A blank name does not replace a real one.
// uses-cert: stamp GOLD 6A0A-49DD-38A0-BE56
TEST(PsAssembler, BlankKeepsTheName)
{
    radio::PsAssembler ps;
    feedTwice(ps, "RADIO101");
    feedTwice(ps, "        ");
    EXPECT_EQ(shown(ps.name()), "RADIO101");
}

/// Badly corrected or lost blocks and control codes carry no text.
// uses-cert: stamp GOLD D720-0A47-25D9-2E6A
TEST(PsAssembler, IgnoresBadBlocksAndControls)
{
    radio::PsAssembler ps;
    feedTwice(ps, "BADNAME!", radio_test::kBleDHeavy);
    feedTwice(ps, "BADNAME!", radio_test::kBleBLost);
    feedTwice(ps, "AB\x01" "DEFGH");
    feedTwice(ps, "AB\x7F" "DEFGH");
    EXPECT_EQ(shown(ps.name()), "-");
    feedTwice(ps, "GOODNAME", radio_test::kBleAllCorrected);
    EXPECT_EQ(shown(ps.name()), "GOODNAME");
}

/// reset() forgets the name and what was half read.
// uses-cert: stamp GOLD 6880-D4CF-1A1F-8716
TEST(PsAssembler, ResetForgets)
{
    radio::PsAssembler ps;
    feedTwice(ps, "RADIO101");
    ps.reset();
    EXPECT_EQ(shown(ps.name()), "-");
    feedPs(ps, "RADIO101");
    EXPECT_EQ(shown(ps.name()), "-");
}

/// Other groups are not a name.
// uses-cert: stamp GOLD D83F-3509-DFAF-C8A9
TEST(PsAssembler, IgnoresOtherGroups)
{
    radio::PsAssembler ps;
    const auto other = radio_test::groupOf({radio_test::kWords, 0});
    ps.apply(other);
    ps.apply(other);
    EXPECT_EQ(shown(ps.name()), "-");
}
