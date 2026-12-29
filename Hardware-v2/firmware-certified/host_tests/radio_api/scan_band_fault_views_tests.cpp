// uses-cert: stamp-file GOLD 5980-AD9E-8502-7947
/// @file
/// The views of the jobs whose band does not boot, over the real runner:
/// failed, an error of the radio, never a cancel (Verifica 1, PR 374).

#include <gtest/gtest.h>

#include "radio/varactor_line.hpp"
#include "radio_api/crystal_job_view_map.hpp"
#include "radio_api/curve_view_map.hpp"
#include "radio_api/scan_view_map.hpp"
#include "scan_service_rig.hpp"

namespace {

using radio_test::ScanServiceRig;
using radio_test::StoreSetup;

/// The factory line, as in use on a board with no record.
const radio::ResolvedVaractor kFactoryInUse{
    .line = radio::VaractorLine::factory(),
    .origin = radio::VaractorOrigin::Factory,
    .nvs = radio::RecordState::Absent};

/// A curve on the first channel of the band.
// uses-cert: stamp GOLD DFAB-8A02-F286-BFE3
radio::ScanRequest curveRequest()
{
    radio::ScanRequest request{.kind = radio::ScanKind::AntennaCurve,
                               .band = radio::Band::Dab};
    request.targets.channels.add(*radio::DabChannel::fromIndex(0));
    return request;
}

/// A crystal job on one station, with the capacitor in use.
// uses-cert: stamp GOLD AB89-C594-7A5E-DB02
radio::ScanRequest crystalRequest()
{
    const auto station = radio::FmFrequency::make(
        core::Frequency<core::kHz>{radio_test::kMidStationKhz});
    return {.kind = radio::ScanKind::Crystal,
            .band = radio::Band::Fm,
            .targets = {.crystal = radio::CrystalJobRequest{
                            .first = *station,
                            .trim = radio::TrimChoice::Keep}}};
}

/// Starts the job on the rig and gives it turns until it ends.
// uses-cert: stamp GOLD 53E4-6E8C-C8BB-F0C0
void runOn(ScanServiceRig& rig, const radio::ScanRequest& request)
{
    ASSERT_TRUE(rig.start(request));
    rig.runToEnd();
}

}  // namespace

// uses-cert: stamp GOLD F776-7AF7-299A-1606
TEST(ScanBandFaultViews, aCurveWhoseDabDoesNotBootFailedOnTheRadio)
{
    ScanServiceRig rig{StoreSetup::BadDab};
    runOn(rig, curveRequest());

    const api::CurveJobView view = radio_api::curveViewOf(
        rig.report(), radio_api::curvePointsOf(rig.base.seams.scans.box),
        kFactoryInUse);

    EXPECT_EQ(view.state, api::CurveJobState::Failed);
    EXPECT_EQ(view.error, api::CurveError::Radio);
}

// uses-cert: stamp GOLD FF98-6928-291C-0D4C
TEST(ScanBandFaultViews, aCrystalJobWhoseFmDoesNotBootFailedOnTheRadio)
{
    ScanServiceRig rig{StoreSetup::BadFm};
    runOn(rig, crystalRequest());

    const api::CrystalJobView view = radio_api::crystalJobViewOf(
        rig.report(), rig.base.seams.scans.crystal.findings(),
        radio_test::kBootResolved);

    EXPECT_EQ(view.state, api::CrystalJobState::Failed);
    EXPECT_EQ(view.error, api::CrystalJobError::Radio);
}

// uses-cert: stamp GOLD EAAF-A779-9791-E237
TEST(ScanBandFaultViews, aSpectrumWhoseDabDoesNotBootFailed)
{
    ScanServiceRig rig{StoreSetup::BadDab};
    runOn(rig, {.kind = radio::ScanKind::Spectrum, .band = radio::Band::Dab});

    const api::SpectrumView view =
        radio_api::spectrumViewOf(rig.base.seams.scans.box);

    EXPECT_EQ(view.state, api::SpectrumState::Failed);
}
