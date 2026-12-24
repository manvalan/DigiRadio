// uses-cert: stamp-file GOLD 3C7D-359B-11E4-7162
/// @file
/// LateRadioScan before and after the radio is attached.
#include <gtest/gtest.h>

#include "composition/late_radio_scan.hpp"

namespace {

constexpr core::Delay<core::ms> kWithin{1};

/// Scans that find a station in DAB and cut every band scan short.
// uses-cert: stamp GOLD 9BE9-596B-25C3-4EF8
class FakeScans final : public api::IRadioScan {
public:
    [[nodiscard]] std::expected<api::ScanOutcome, api::PortFailure>
    // uses-cert: stamp GOLD 3DCD-940D-5AC8-A987
    scanStation(const api::ScanRequest& request,
                core::Delay<core::ms> /*within*/) override
    {
        api::ScanOutcome outcome;
        outcome.band = request.band;
        outcome.match = api::ScanMatch::Found;
        return outcome;
    }

    // uses-cert: stamp GOLD C673-EC47-10FF-B2B0
    [[nodiscard]] std::expected<api::BandScanView, api::PortFailure> scanBand(
        api::TunerBand /*band*/, core::Delay<core::ms> /*within*/) override
    {
        api::BandScanView view;
        view.completeness = api::ScanCompleteness::Incomplete;
        return view;
    }
};

/// A search of DAB.
// uses-cert: stamp GOLD D519-002B-6E39-CCFF
api::ScanRequest dabSearch()
{
    api::ScanRequest request;
    request.band = api::TunerBand::Dab;
    return request;
}

}  // namespace

// uses-cert: stamp GOLD 91B1-7AAD-1923-C67E
TEST(LateRadioScan, EveryCallIsUnavailableBeforeTheRadioExists)
{
    composition::LateRadioScan scan;
    const auto unavailable = api::PortFailure::Unavailable;

    EXPECT_EQ(scan.scanStation(dabSearch(), kWithin).error(), unavailable);
    EXPECT_EQ(scan.scanBand(api::TunerBand::Fm, kWithin).error(), unavailable);
}

// uses-cert: stamp GOLD F489-399E-8594-57FF
TEST(LateRadioScan, EveryCallGoesToTheAttachedScans)
{
    FakeScans real;
    composition::LateRadioScan scan;
    scan.attach(real);

    const auto found = scan.scanStation(dabSearch(), kWithin);
    EXPECT_EQ(found->match, api::ScanMatch::Found);
    EXPECT_EQ(found->band, api::TunerBand::Dab);
    EXPECT_EQ(scan.scanBand(api::TunerBand::Fm, kWithin)->completeness,
              api::ScanCompleteness::Incomplete);
}
