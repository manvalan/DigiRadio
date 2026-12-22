// uses-cert: stamp-file GOLD E0CE-C56B-7082-577F
/// @file
/// LateRadioScan before and after the radio is attached.
#include <gtest/gtest.h>

#include "composition/late_radio_scan.hpp"

namespace {

constexpr core::Delay<core::ms> kWithin{1};

/// Scans that find a station in DAB and cut every band scan short.
// uses-cert: stamp GOLD 98CD-E250-1165-1004
class FakeScans final : public api::IRadioScan {
public:
    [[nodiscard]] std::expected<api::ScanOutcome, api::PortFailure>
    // uses-cert: stamp GOLD 9958-BF81-3BDB-850F
    scanStation(const api::ScanRequest& request,
                core::Delay<core::ms> /*within*/) override
    {
        api::ScanOutcome outcome;
        outcome.band = request.band;
        outcome.match = api::ScanMatch::Found;
        return outcome;
    }

    // uses-cert: stamp GOLD 157A-9D82-7DED-BD69
    [[nodiscard]] std::expected<api::BandScanView, api::PortFailure> scanBand(
        api::TunerBand /*band*/, core::Delay<core::ms> /*within*/) override
    {
        api::BandScanView view;
        view.completeness = api::ScanCompleteness::Incomplete;
        return view;
    }
};

/// A search of DAB.
// uses-cert: stamp GOLD BE38-8C3E-2781-4D64
api::ScanRequest dabSearch()
{
    api::ScanRequest request;
    request.band = api::TunerBand::Dab;
    return request;
}

}  // namespace

// uses-cert: stamp GOLD C164-29D5-4038-9CDE
TEST(LateRadioScan, EveryCallIsUnavailableBeforeTheRadioExists)
{
    composition::LateRadioScan scan;
    const auto unavailable = api::PortFailure::Unavailable;

    EXPECT_EQ(scan.scanStation(dabSearch(), kWithin).error(), unavailable);
    EXPECT_EQ(scan.scanBand(api::TunerBand::Fm, kWithin).error(), unavailable);
}

// uses-cert: stamp GOLD D34B-722F-CC7B-076B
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
