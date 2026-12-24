// uses-cert: stamp-file GOLD 8A4B-8670-613A-137F
/// @file
/// Host tests of the spectra.

#include <gtest/gtest.h>

#include <array>

#include "fake_dab_band.hpp"
#include "scan_service_rig.hpp"

namespace {

using radio::ScanState;

constexpr radio::ScanRequest kFm{.kind = radio::ScanKind::Spectrum};
constexpr radio::ScanRequest kDab{.kind = radio::ScanKind::Spectrum,
                                  .band = radio::Band::Dab};

/// The points of the spectrum.
// uses-cert: stamp GOLD A934-EFDD-463A-2E26
std::size_t points(const radio_test::ScanServiceRig& rig)
{
    std::array<std::optional<radio::SpectrumPoint>,
               radio::kScanPointCapacity>
        out{};
    return rig.base.seams.scans.box.copyPoints(0, out);
}

// uses-cert: stamp GOLD 877F-1A8B-4040-EA73
TEST(ScanSpectrum, measuresTheWholeFmBand)
{
    radio_test::ScanServiceRig rig;
    ASSERT_TRUE(rig.start(kFm));

    rig.runToEnd();

    EXPECT_EQ(rig.report().state, ScanState::Done);
    EXPECT_EQ(rig.report().progress.value(), radio::kScanWholePercent);
    EXPECT_EQ(points(rig), radio::kScanPointCapacity);
}

// uses-cert: stamp GOLD 7A4A-DE2B-0D1E-EB06
TEST(ScanSpectrum, measuresEveryDabChannel)
{
    radio_test::ScanServiceRig rig;
    radio_test::FakeDabBand dab;
    rig.base.chip.replies().air().dab = &dab;
    ASSERT_TRUE(rig.start(kDab));

    rig.runToEnd();

    EXPECT_EQ(points(rig), radio::kDabChannelCount);
}

// uses-cert: stamp GOLD 21C9-AEB0-E008-FFE8
TEST(ScanSpectrum, isBusyWhileItRuns)
{
    radio_test::ScanServiceRig rig;
    ASSERT_TRUE(rig.start(kFm));

    EXPECT_EQ(rig.start(kDab).error(), radio::RadioError::Busy);
    EXPECT_EQ(rig.report().state, ScanState::Running);
}

// uses-cert: stamp GOLD 6F35-0DA8-05AB-A4DC
TEST(ScanSpectrum, isPartialWhenItsTimeEnds)
{
    radio_test::ScanServiceRig rig;
    auto request = kFm;
    request.budget = radio_test::kShortBudget;
    rig.base.chip.replies().air().fm = nullptr;
    ASSERT_TRUE(rig.start(request));
    rig.base.bench.time.waitMs(
        static_cast<std::uint32_t>(radio_test::kShortBudget.value()));

    rig.runToEnd();

    EXPECT_EQ(rig.report().completeness,
              radio::ScanCompleteness::Incomplete);
}

}  // namespace
