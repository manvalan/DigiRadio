// uses-cert: stamp-file GOLD 2B22-C13F-523E-3379
/// @file
/// Host tests of the service list a DAB scan publishes for an ensemble.

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <iostream>
#include <vector>

#include "fake_dab_band.hpp"
#include "scan_service_rig.hpp"

namespace {

/// A full DAB scan.
constexpr radio::ScanRequest kFull{.kind = radio::ScanKind::Full,
                                   .band = radio::Band::Dab};

/// A rig with one ensemble on the air.
// uses-cert: stamp GOLD FE3F-8C5D-E3A8-04B2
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

    /// The first entry of the list.
    // uses-cert: stamp GOLD DD31-B8F2-3CEB-038C
    radio::FoundDab first() const
    {
        std::array<std::optional<radio::FoundDab>, 1> out{};
        static_cast<void>(base.seams.scans.box.copyDab(0, out));
        return out.front().value();
    }

    /// Ensembles on the air.
    radio_test::FakeDabBand dab;
};

/// Lists that change at every look for longer than the wait.
// uses-cert: stamp GOLD AFFA-E9DF-37EF-F262
std::vector<std::size_t> restlessGrowth()
{
    std::vector<std::size_t> counts(radio_test::kRestlessLooks);
    for (std::size_t look = 0; look < counts.size(); ++look) {
        counts[look] = look % 2 == 0 ? radio_test::kShortList
                                     : radio_test::kWholeList;
    }
    return counts;
}

}  // namespace

/// R5: a list that grows (2, then 5, then 5 for a second) is published
/// whole, not as its first part.
// uses-cert: stamp GOLD 6146-2977-6DAC-A0B2
TEST(ScanDabList, waitsForTheListToSettle)
{
    Rig rig({.services = radio_test::kWholeList,
             .growth = {radio_test::kShortList}});

    EXPECT_EQ(rig.scan(), radio_test::kWholeList);
    EXPECT_EQ(rig.first().list, radio::ListWait::Settled);
}

/// R5: the data services of a list are left out, the programmes listed.
// uses-cert: stamp GOLD FD37-0A26-1AF6-3DA8
TEST(ScanDabList, listsOnlyTheProgrammes)
{
    Rig rig({.services = radio_test::kWholeList,
             .data = radio_test::kDataServices});

    EXPECT_EQ(rig.scan(), radio_test::kWholeList - radio_test::kDataServices);
}

/// R5: a programme without a component cannot be tuned, so it is left
/// out of the list.
// uses-cert: stamp GOLD 9D06-AD75-EDB2-A6C2
TEST(ScanDabList, leavesOutTheServicesWithoutComponents)
{
    Rig rig({.services = radio_test::kWholeList,
             .bare = radio_test::kBareServices});

    EXPECT_EQ(rig.scan(), radio_test::kWholeList - radio_test::kBareServices);
}

/// R5, choice 4c: a list that never settles is published as it last was,
/// and marked partial.
// uses-cert: stamp GOLD A02A-71EE-364B-CAA9
TEST(ScanDabList, publishesTheLastListAsPartialWhenItNeverSettles)
{
    Rig rig({.growth = restlessGrowth()});

    EXPECT_GT(rig.scan(), 0U);
    EXPECT_EQ(rig.first().list, radio::ListWait::TimedOut);
}

/// An ensemble whose list never comes is left with nothing listed.
// uses-cert: stamp GOLD 3BDC-3E0A-40B8-3730
TEST(ScanDabList, leavesAnEnsembleWhoseListNeverComes)
{
    Rig rig({.looks = radio_test::kNeverReady});

    EXPECT_EQ(rig.scan(), 0U);
    EXPECT_EQ(rig.report().state, radio::ScanState::Done);
}

namespace {

/// Milliseconds a full scan takes when every channel carries this.
// uses-cert: stamp GOLD 1729-105F-B738-4896
std::uint64_t fullScanMs(const radio_test::BandEnsemble& ensemble)
{
    Rig rig(ensemble);
    for (std::uint8_t each = 0; each < radio::kDabChannelCount; ++each) {
        rig.dab.air(each, ensemble);
    }
    const std::uint64_t start = rig.base.bench.time.nowMs();
    static_cast<void>(rig.scan());
    EXPECT_EQ(rig.report().state, radio::ScanState::Done);
    return rig.base.bench.time.nowMs() - start;
}

/// The bounds of a scan of every channel, each waiting this long for its
/// list: at least the waits, at most one more poll on each channel.
// uses-cert: stamp GOLD 97A0-ADE1-C7BA-1EB7
void expectWaits(std::uint64_t measured, core::Delay<core::ms> wait)
{
    const auto channels = static_cast<std::uint64_t>(radio::kDabChannelCount);
    const auto least = static_cast<std::uint64_t>(wait.value()) * channels;
    const auto poll =
        static_cast<std::uint64_t>(radio::kScanPollPeriod.value());
    EXPECT_GE(measured, least);
    EXPECT_LE(measured, least + poll * channels);
}

}  // namespace

/// Condition 3: a full scan of a band where every channel carries an
/// ensemble. Before the wait both took 49 ms of the fake clock (the list
/// came at the first look and was taken); now a list that is there at
/// once costs kServiceListSettle more on each channel, one that never
/// settles kServiceListWait (the worst case).
// uses-cert: stamp GOLD AA23-9481-B560-9461
TEST(ScanDabList, measuresTheLengtheningOfAFullScan)
{
    const std::uint64_t settled = fullScanMs({});
    const std::uint64_t restless = fullScanMs({.growth = restlessGrowth()});
    std::cout << "[ measure  ] full DAB scan, every channel an ensemble: "
              << "list settled at once " << settled << " ms, list never "
              << "settled " << restless << " ms\n";
    expectWaits(settled, radio::kServiceListSettle);
    expectWaits(restless, radio::kServiceListWait);
}
