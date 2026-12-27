// uses-cert: stamp-file GOLD AF13-3D08-CF35-DEA9
/// @file
/// Host tests of the service list a DAB scan publishes for an ensemble.

#include <gtest/gtest.h>

#include <array>

#include "fake_dab_band.hpp"
#include "scan_service_rig.hpp"

namespace {

/// A full DAB scan.
constexpr radio::ScanRequest kFull{.kind = radio::ScanKind::Full,
                                   .band = radio::Band::Dab};

/// A rig with one ensemble on the air.
// uses-cert: stamp GOLD DBC6-B731-3542-36F8
struct Rig : radio_test::ScanServiceRig {
    /// Puts the ensemble on the first channel.
    // uses-cert: stamp GOLD B1BE-EB0E-8265-EA7E
    explicit Rig(const radio_test::BandEnsemble& ensemble)
    {
        base.chip.replies().air().dab = &dab;
        dab.air(radio_test::kFirstChannel, ensemble);
    }

    /// Services the scan of the whole band lists.
    // uses-cert: stamp GOLD 7E2A-8CDE-8C43-65B0
    std::size_t scan()
    {
        EXPECT_TRUE(start(kFull));
        runToEnd();
        std::array<std::optional<radio::FoundDab>, radio::kScanDabCapacity>
            out{};
        return base.seams.scans.box.copyDab(0, out);
    }

    /// Ensembles on the air.
    radio_test::FakeDabBand dab;
};

}  // namespace

/// R5 today: the first list that is not empty is the one published.
// uses-cert: stamp GOLD 10E7-B7BA-0070-9057
TEST(ScanDabList, publishesTheFirstListThatIsNotEmpty)
{
    Rig rig({.services = radio_test::kWholeList,
             .growth = {radio_test::kShortList}});

    EXPECT_EQ(rig.scan(), radio_test::kShortList);
}

/// R5 today: data services are listed with the programmes.
// uses-cert: stamp GOLD 866B-4F02-9176-52A5
TEST(ScanDabList, listsTheDataServicesToo)
{
    Rig rig({.services = radio_test::kWholeList,
             .data = radio_test::kDataServices});

    EXPECT_EQ(rig.scan(), radio_test::kWholeList);
}

/// An ensemble whose list never comes is left with nothing listed.
// uses-cert: stamp GOLD 3BDC-3E0A-40B8-3730
TEST(ScanDabList, leavesAnEnsembleWhoseListNeverComes)
{
    Rig rig({.looks = radio_test::kNeverReady});

    EXPECT_EQ(rig.scan(), 0U);
    EXPECT_EQ(rig.report().state, radio::ScanState::Done);
}
