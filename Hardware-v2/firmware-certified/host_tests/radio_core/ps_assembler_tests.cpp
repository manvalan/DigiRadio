// uses-cert: stamp-file GOLD 1BB7-347B-2C7F-18A8
/// @file
/// Host tests of the programme service name; vectors of the legacy tests.

#include <gtest/gtest.h>

#include "radio/ps_assembler.hpp"
#include "rds_station.hpp"

namespace {

using radio_test::feedPs;

/// The published name, or "-".
// uses-cert: stamp GOLD A0AE-CED5-F020-E614
std::string_view shown(const std::optional<radio::PsName>& name)
{
    return name ? name->view() : std::string_view("-");
}

/// Feeds a name twice, as the confirmation needs.
// uses-cert: stamp GOLD E599-92E8-90F2-C753
void feedTwice(radio::PsAssembler& ps, std::string_view name,
               std::uint8_t errors = 0)
{
    feedPs(ps, name, errors);
    feedPs(ps, name, errors);
}

}  // namespace

/// Nothing after one pass, the name after two.
// uses-cert: stamp GOLD 4A0B-997B-C33F-1BA3
TEST(PsAssembler, PublishesAfterTwoPasses)
{
    radio::PsAssembler ps;
    feedPs(ps, "RADIO101");
    EXPECT_EQ(shown(ps.name()), "-");
    feedPs(ps, "RADIO101");
    EXPECT_EQ(shown(ps.name()), "RADIO101");
}

/// Three segments are not a name.
// uses-cert: stamp GOLD CD1B-7A1B-3E73-85F7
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
// uses-cert: stamp GOLD 30DD-EB6F-B234-99E9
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
// uses-cert: stamp GOLD DACD-9785-FEC1-2BF3
TEST(PsAssembler, BlankKeepsTheName)
{
    radio::PsAssembler ps;
    feedTwice(ps, "RADIO101");
    feedTwice(ps, "        ");
    EXPECT_EQ(shown(ps.name()), "RADIO101");
}

/// Badly corrected or lost blocks and control codes carry no text.
// uses-cert: stamp GOLD 1EDA-237D-6ECC-7844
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
// uses-cert: stamp GOLD 7D6E-F117-5AF8-E7B7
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
// uses-cert: stamp GOLD BF86-F0BB-188D-3224
TEST(PsAssembler, IgnoresOtherGroups)
{
    radio::PsAssembler ps;
    const auto other = radio_test::groupOf({radio_test::kWords, 0});
    ps.apply(other);
    ps.apply(other);
    EXPECT_EQ(shown(ps.name()), "-");
}
