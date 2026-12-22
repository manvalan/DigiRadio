// uses-cert: stamp-file GOLD 927A-500A-987A-5357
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
// uses-cert: stamp GOLD 599F-883B-F750-82AB
struct Rig : radio_test::ScanServiceRig {
    // uses-cert: stamp GOLD D3BA-CB73-1731-CB62
    Rig() { base.chip.replies().air().dab = &dab; }

    /// Runs the request to its end.
    // uses-cert: stamp GOLD FB4B-9F03-7CE9-0A38
    void scan(const radio::ScanRequest& request)
    {
        ASSERT_TRUE(start(request));
        runToEnd();
    }

    /// Services of the list.
    // uses-cert: stamp GOLD 7E6D-0740-774C-FC7D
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
// uses-cert: stamp GOLD 78EE-3F77-42AA-CA8E
radio::ScanRequest find(std::string_view name)
{
    auto request = kFull;
    request.kind = radio::ScanKind::Find;
    request.name = radio::StationText::fitted(name);
    return request;
}

// uses-cert: stamp GOLD FE03-1EE2-A7F3-82E0
TEST(ScanDab, endsOnAnEmptyBand)
{
    Rig rig;

    rig.scan(kFull);

    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(rig.listed(), 0U);
    EXPECT_EQ(rig.report().tally.steps, radio::kDabChannelCount);
}

// uses-cert: stamp GOLD 2EE1-7405-8E9F-06D5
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

// uses-cert: stamp GOLD B7D6-094E-596A-248E
TEST(ScanDab, leavesOutAPoorEnsemble)
{
    Rig rig;
    rig.dab.air(radio_test::kFirstChannel, {.fic = radio_test::kPoorFic});

    rig.scan(kFull);

    EXPECT_EQ(rig.listed(), 0U);
}

// uses-cert: stamp GOLD A558-5262-CBB1-E931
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

// uses-cert: stamp GOLD DE25-CD3C-D7CF-5824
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
