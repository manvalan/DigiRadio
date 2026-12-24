// uses-cert: stamp-file GOLD 09BB-5708-365F-9AB0
/// @file
/// Host tests of the DAB scan.

#include <gtest/gtest.h>

#include <array>

#include "fake_dab_band.hpp"
#include "scan_service_rig.hpp"

namespace {

using radio::ScanState;

/// A full DAB scan.
constexpr radio::ScanRequest kFull{.kind = radio::ScanKind::Full,
                                   .band = radio::Band::Dab};

/// A rig with ensembles on the air.
// uses-cert: stamp GOLD 876A-5A73-C1BD-D2CC
struct Rig : radio_test::ScanServiceRig {
    // uses-cert: stamp GOLD B3F9-E082-52CC-D909
    Rig() { base.chip.replies().air().dab = &dab; }

    /// Runs the request to its end.
    // uses-cert: stamp GOLD F06F-B97A-AD97-28E8
    void scan(const radio::ScanRequest& request)
    {
        ASSERT_TRUE(start(request));
        runToEnd();
    }

    /// Services of the list.
    // uses-cert: stamp GOLD E4D6-03BC-B051-5771
    std::size_t listed() const
    {
        std::array<std::optional<radio::FoundDab>,
                   radio::kScanDabCapacity>
            out{};
        return base.seams.scans.box.copyDab(0, out);
    }

    /// Ensembles on the air.
    radio_test::FakeDabBand dab;
};

/// A search by a name on DAB.
// uses-cert: stamp GOLD 84C9-9B72-20B7-B1C1
radio::ScanRequest find(std::string_view name)
{
    auto request = kFull;
    request.kind = radio::ScanKind::Find;
    request.name = radio::StationText::fitted(name);
    return request;
}

// uses-cert: stamp GOLD 0D60-29D1-1451-D0B8
TEST(ScanDab, endsOnAnEmptyBand)
{
    Rig rig;

    rig.scan(kFull);

    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(rig.listed(), 0U);
    EXPECT_EQ(rig.report().tally.steps, radio::kDabChannelCount);
}

// uses-cert: stamp GOLD F297-6465-8F3B-8D62
TEST(ScanDab, listsTheServicesOfEveryEnsemble)
{
    Rig rig;
    rig.dab.air(radio_test::kFirstChannel, {});
    rig.dab.air(radio_test::kSecondChannel,
                {.looks = radio_test::kLateList});

    rig.scan(kFull);

    EXPECT_EQ(rig.listed(),
              radio_test::kFewServices + radio_test::kFewServices);
}

// uses-cert: stamp GOLD 3AE6-4AD8-8512-9DAD
TEST(ScanDab, leavesOutAPoorEnsemble)
{
    Rig rig;
    rig.dab.air(radio_test::kFirstChannel, {.fic = radio_test::kPoorFic});

    rig.scan(kFull);

    EXPECT_EQ(rig.listed(), 0U);
}

// uses-cert: stamp GOLD 6E13-C4D0-5B97-116A
TEST(ScanDab, saysSoWhenTheServicesDoNotFit)
{
    Rig rig;
    for (std::uint8_t each = 0; each < radio_test::kManyEnsembles; ++each) {
        rig.dab.air(each, {.services = radio_test::kFullServices});
    }

    rig.scan(kFull);

    EXPECT_EQ(rig.listed(), radio::kScanDabCapacity);
    EXPECT_EQ(rig.report().completeness,
              radio::ScanCompleteness::Incomplete);
}

// uses-cert: stamp GOLD 9B5C-D90B-0A1F-82D7
TEST(ScanDab, findsAServiceByItsNameAndPlaysIt)
{
    Rig rig;
    rig.dab.air(radio_test::kFirstChannel, {});
    rig.dab.air(radio_test::kSecondChannel, {});

    rig.scan(find(radio_test::kSecondEnsembleName));

    ASSERT_TRUE(rig.report().tally.match.has_value());
    EXPECT_EQ(*rig.report().tally.match, radio_test::kFewServices);
    const auto opcodes = rig.base.opcodes();
    EXPECT_NE(std::ranges::find(opcodes, radio_test::kSeenStart),
              opcodes.end());
}

}  // namespace
